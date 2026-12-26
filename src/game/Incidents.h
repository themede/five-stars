// =============================================================================
//  Incidents.h - small things that happen in the street while the player goes about.
//
//  Every few minutes something starts not far off: a bag is snatched, a cat sits in a
//  tree, a cart rolls away from its owner. Nobody asks the player to do anything. He
//  may step in, look on or walk by, and each of these is an answer that somebody
//  remembers: days later there is a word of thanks, a price kept low, or a man who
//  has been waiting at a corner.
//
//      IncidentGround     places on the pavement and ways between them
//      IncidentPlay       one incident at work: people, things, talk (IncidentsStage.h)
//      IncidentInfo       what there is to know of a kind without playing it
//      IncidentBook       what has happened, what is owed, its text for the save file
//      Incidents          the one object the game holds: when, where, which
//
//  Like CityEvents it draws nothing: people and event things come out as an EventScene,
//  its own things as IncidentPiece (IncidentsThings.h), animals as AnimalPose.
//  It thinks in steps of a thirtieth of a second whatever the frame, and shows what
//  is between two of them.
//
//      incidents.init(city, roads, tops, &detail, walk);
//      each frame:  incidents.update(feed, dt);     then scene(), offer(), choices(), take...()
//
//  Units: metres, seconds, whole dollars, hours 0..24. Day 0 is a Monday.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "CityEvents.h"
#include "IncidentsGround.h"
#include "IncidentsThings.h"
#include "../world/NyAnimals.h"

namespace pm {
class IncidentPlay;

struct IncidentFeed {
    double seconds = 0.0;                // the movers' clock
    int    day = -1;                     // -1: midnights are counted here
    float  hour = 12.0f;
    Vec3   eye, aim = Vec3(0, 0, 1);     // the camera
    Vec3   player, velocity;             // the feet; at the wheel the car, on the road
    bool   driving = false;
    float  carYaw = 0.0f;
    bool   press = false, held = false;  // F: went down this frame, is down
    int    choice = -1;                  // a number key went down: 0..3
    bool   away = false;                 // a menu, a map: everything stands still
    bool   busy = false;                 // a mission, a job, a game, indoors, in a train: nothing new begins
    bool   danger = false;               // shots, a fight, the police after him
    bool   police = false;               // an officer in sight
    int    stars = 0, money = 0;
    float  rain = 0.0f, snow = 0.0f;     // 0..1
    Vec3   wind;
};

// What becomes of it some days later.
enum class IncidentAfter : uint8_t { None = 0, Thanks, Word, Discount, Rival };
struct IncidentEnding {
    const char* key;
    const char* note;                    // for the notebook; {street} is filled in
    int   pay = 0;                       // dollars at once
    IncidentAfter after = IncidentAfter::None;
    const char* who = "";                // from whom
    const char* text = "";               // what they say or write then
    int   worth = 0;                     // Thanks, Word: dollars. Discount: per cent. Rival: what he asks
    int   shop = -1;                     // Discount: a ShopKind
};

namespace incidentsky { enum : uint8_t { any = 0, dry = 1, wet = 2, hot = 4 }; }
namespace incidentzone {
constexpr uint32_t bit(NyZone z) { return 1u << (int)z; }
constexpr uint32_t busy = bit(NyZone::Tower) | bit(NyZone::Midrise) | bit(NyZone::Landmark) | bit(NyZone::Shops) | bit(NyZone::Fair);
constexpr uint32_t homes = bit(NyZone::Tenement) | bit(NyZone::Brownstone) | bit(NyZone::Frame) | bit(NyZone::Flats) | bit(NyZone::Loft);
constexpr uint32_t yards = bit(NyZone::Warehouse) | bit(NyZone::Loft) | bit(NyZone::Strip) | bit(NyZone::Quay) | bit(NyZone::Shore);
constexpr uint32_t any = ~0u;
}
struct IncidentInfo {
    const char* key;                     // for the save file: never changed
    const char* title;
    IncidentSpot spot = IncidentSpot::Pavement;
    uint32_t zones = incidentzone::any;
    float hour0 = 7.0f, hour1 = 22.0f;   // may go over midnight
    uint8_t sky = incidentsky::any;
    float weight = 1.0f;                 // 0: only when it is owed
    bool  crime = false;                 // not under a policeman's nose
    bool  wheels = false;                // needs the player's car, and may begin while he drives
    float to0 = 0.0f, to1 = 0.0f;        // a second place this far off, on foot; 0: none
    IncidentSpot to = IncidentSpot::Pavement;
    uint32_t shops = 0;                  // of ShopKind, for IncidentSpot::Shop
    const char* undone = "";             // the ending when he walks by, and when he begins and walks off
    const char* dropped = "";
    std::vector<IncidentEnding> endings;
    std::unique_ptr<IncidentPlay> (*make)() = nullptr;
    int ending(const std::string& k) const { for (size_t i = 0; i < endings.size(); ++i) if (k == endings[i].key) return (int)i; return -1; }
};
const std::vector<IncidentInfo>& incidentKinds();
int incidentKind(const std::string& key);        // -1: no such kind

// ---- what is remembered ----------------------------------------------------------------
struct IncidentNote { int kind = 0, ending = 0, day = 0; float x = 0, z = 0; };
struct IncidentDebt { int kind = 0, ending = 0, due = 0, until = 0; float x = 0, z = 0; };      // days
class IncidentBook {
public:
    std::vector<IncidentNote> notes;     // oldest first, the last kNotes of them
    std::vector<IncidentDebt> debts;
    std::vector<int> last;               // by kind: the day it last happened, -1000 never
    std::vector<int> times;
    int  day = 0;
    float quiet = 95.0f;                 // seconds until the next may begin

    IncidentBook();
    void add(int kind, int ending, const Vec3& at, uint32_t seed);
    int  discount(int shop) const;       // per cent
    const IncidentEnding& of(const IncidentDebt& d) const;
    std::string save() const;
    bool load(const std::string& text);  // text that is no book changes nothing
    static constexpr int kNotes = 60;
};
struct IncidentEntry { std::string title, text; int day = 0; };           // a page of the notebook

// ---- what the player sees ----------------------------------------------------------------
struct IncidentLine { std::string who, text; Vec3 pos; float left = 0.0f; bool yours = false, bark = false; };
struct IncidentMark { Vec3 pos; std::string name; bool goal = false; };   // goal: go there; else: something is going on
// For a test or a hint: what can be done now, the most likely first.
struct IncidentTask {
    enum Kind : int { Go = 0, Drive, Press, Hold } kind = Go;
    Vec3 at;
    float r = 1.0f;
    std::string prompt;
};
struct IncidentCall { WagonKind kind; Vec3 at; };                        // for CityService::call
struct IncidentRoadUser { Vec3 pos, vel; float half = .4f, wide = .4f; Vec3 fwd = Vec3(0, 0, 1); };       // on a roadway: for whoever drives

class Incidents {
public:
    Incidents();
    ~Incidents();
    void init(const NewYork& city, const RoadNet& roads, const StandTops& tops, const NyDetail* detail, const WalkNet& walk, uint32_t seed = 0x1D0Cu);
    void update(const IncidentFeed& f, float dt);

    // ---- to be drawn ----
    const EventScene& scene() const { return m_scene; }
    void addTo(EventScene& all) const;                                   // for one CityEventsDraw over both
    const std::vector<IncidentPiece>& things() const { return m_things; }
    const std::vector<AnimalPose>& animals() const { return m_animals; }
    const std::vector<IncidentRoadUser>& inRoad() const { return m_inRoad; }

    // ---- to be read ----
    bool offer(char* out, int n) const;                                  // "F  give him a hand"
    const std::vector<std::string>& choices() const { return m_choices; }        // number keys, while not empty
    const std::vector<IncidentLine>& lines() const { return m_lines; }
    const std::string& objective() const { return m_goal; }
    float timeLeft() const;                                              // -1: no hurry
    float share() const;                                                 // of what F is held for, 0..1
    bool  notice(char* out, int n);
    void  marks(std::vector<IncidentMark>& out) const;
    std::vector<IncidentEntry> notebook() const;                         // newest first
    int   passengers() const;                                            // sitting in the player's car

    // ---- to be done, once ----
    int   takeCash() { const int v = m_cash; m_cash = 0; return v; }
    int   takeStars() { const int v = m_stars; m_stars = 0; return v; }  // + trouble, - somebody spoke up for him
    bool  takeCall(IncidentCall& out);
    int   discount(int shop) const { return m_book.discount(shop); }

    std::string save() const { return m_book.save(); }
    bool load(const std::string& text);

    // ---- for a test, a menu, a picture ----
    bool  begin(int kind, const Vec3& around, float least = 12.0f, float most = 90.0f, const IncidentDebt* owed = nullptr);
    void  stop();                                                        // as if it had never been
    const IncidentPlay* play() const { return m_play.get(); }
    int   kind() const { return m_kind; }                                // -1: nothing is on
    bool  over() const;                                                  // it has ended, and its people are on their way
    const std::string& lastEnding() const { return m_lastEnding; }
    const std::vector<IncidentTask>& tasks() const;
    const IncidentBook& book() const { return m_book; }
    IncidentGround& ground() { return m_ground; }
    // How likely each kind is at this moment and place, all else aside.
    float weigh(int kind, const IncidentFeed& f, NyZone zone) const;
    float gap(const IncidentFeed& f, NyZone zone);                       // seconds from one to the next

    static constexpr float kStep = 1.0f / 30.0f;

private:
    void think(const IncidentFeed& f);
    bool plan(const IncidentFeed& f);
    void settleUp(const IncidentFeed& f);
    bool debts(const IncidentFeed& f);
    void show(const IncidentFeed& f);
    float rnd();
    void say(const std::string& s) { if (m_notices.size() < 6) m_notices.push_back(s); }

    IncidentGround m_ground;
    IncidentBook   m_book;
    std::unique_ptr<IncidentPlay> m_play;
    mutable std::vector<IncidentTask> m_tasks;                           // on a hill: the same, where they are to be done
    int   m_kind = -1, m_wantKind = -1, m_wantTries = 0;
    IncidentPlace m_wantAt, m_wantTo;
    IncidentDebt m_wantDebt;
    bool  m_owes = false;
    bool  m_haveAt = false;
    uint32_t m_rng = 1;
    float m_left = 0.0f, m_hourWas = -1.0f, m_wordIn = 20.0f;
    bool  m_settled = false;
    IncidentFeed m_feed;                 // keys that went down wait here for the next step
    EventScene m_scene;
    std::vector<IncidentPiece> m_things;
    std::vector<AnimalPose> m_animals;
    std::vector<IncidentRoadUser> m_inRoad;
    std::vector<IncidentLine> m_lines;
    std::vector<std::string> m_choices, m_notices;
    std::vector<IncidentCall> m_calls;
    std::string m_goal, m_lastEnding;
    int   m_cash = 0, m_stars = 0;
};

} // namespace pm
