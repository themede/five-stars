// =============================================================================
//  CityEvents.h - what happens in New York and Kings, and when.
//
//  Every day has a few events: a parade, a street fair, a burst main, a wedding. The
//  calendar is a pure function of the day and a seed; no two of a day share a street.
//  An event closes its roads, is built up, runs, is cleared away and gives the roads
//  back. Where each person and each thing of it is depends on the hour, the movers'
//  clock and what the player has done in it, so the same moment is the same twice.
//
//  The director knows no renderer and no traffic. It fills lists: people with poses
//  (EventPerson), things (EventThing in NyEventThings.h), lorries, puffs of steam,
//  lamps, noises, boxes to walk into, gates across roads. CityEventsDraw.h turns
//  them into models and bodies.
//
//      events.init(city, net, tops, &detail);     // after standTops, before the parts are emptied
//      each frame:  events.update(feed, dt);      // then scene(), offer(), takeReward()
//
//  Units: metres, seconds, hours 0..24. Day 0 is a Monday, the first of January.
//
//  relief: what is given and what is got is where it is in the world. EventGround alone,
//  and what is asked of it, is on the flat plan the town was laid out on.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "FolkPose.h"
#include "../audio/CityVoices.h"
#include "../world/NewYork.h"
#include "../world/NyEventThings.h"
#include "../world/NyWagon.h"
#include "../world/StandTops.h"

namespace pm {

enum class CityEventKind : int {
    Parade = 0, StreetFair, FilmShoot, WaterMain, SteamPipe, HouseFire, CraneLift, Marathon,
    Protest, FarmersMarket, Fireworks, BallGame, Wedding, PowerCut, FirstSnow, FairNight, Count
};
constexpr int kCityEventKinds = (int)CityEventKind::Count;
enum class EventPhase : int { Before = 0, Closing, Building, Running, Clearing, Over };

// One event of one day. The hours follow each other; the roads are shut from `from` to `over`.
struct EventPlan {
    CityEventKind kind = CityEventKind::Parade;
    int      day = 0, site = 0, number = 0;        // number: never the same twice
    float    from = 0, build = 0, run = 0, clear = 0, over = 0;
    uint32_t seed = 1;
    EventPhase phase(float hour) const {
        return hour < from ? EventPhase::Before : hour < build ? EventPhase::Closing : hour < run ? EventPhase::Building
             : hour < clear ? EventPhase::Running : hour < over ? EventPhase::Clearing : EventPhase::Over;
    }
};

// ---- what the player can do in it -------------------------------------------------
enum class EventPlay : int {
    Visit = 0,           // each spot in any order, F held for `hold` seconds at each
    Carry,               // from spot 0 to the others, one at a time
    Follow,              // stay at a moving spot with F held, `hold` seconds in all
    Timing,              // press F at spot 0 when the moment is right, `count` times
    Cue,                 // stand on spot 0, go to spot 1 when told and not before
    Aim                  // at spot 0 with F held, looking at `aim`, `hold` seconds in all
};
struct EventInfo {
    const char* name;            // "Harvest parade"
    const char* what;            // for the notebook: one line
    EventPlay play;
    int   count;
    float hold;
    const char* offer;           // "hold a rope of the balloon"
    const char* thanks;
    int   reward;                // dollars
    float hours[4];              // closing, building, running, clearing: how long each is
    float first, last;           // the earliest and the latest hour it may start to run
};
const EventInfo& cityEventInfo(CityEventKind k);

// ---- what there is to be seen, heard and bumped into -------------------------------
enum class EventPose : uint8_t {
    Folk = 0,                    // any FolkAct, on the spot
    Walk, March,                 // `travel` metres along: the feet come from it. Walk uses `carry`
    Drum, BassDrum, Trumpet, Trombone, Baton,        // on the march, or standing when speed is 0
    Rope, Sign, Banner, Wave,    // walking or standing too
    Run,
    Cheer, Throw, Hose, Signal, Film, Boom, Dig, Direct,
    Pitch, Bat, Catcher, Ready, Mallet, Offer, Shout,
    Count
};
struct EventPerson {
    Vec3      pos;                       // the ground under them
    float     yaw = 0.0f;
    EventPose pose = EventPose::Folk;
    FolkAct   act = FolkAct::Stand;
    FolkCarry carry = FolkCarry::Free;
    EventThing prop = EventThing::Count; // a sign, a drum: whatever the pose holds
    uint8_t   raised = 0;                // on something the event brought: a stand, a crate, a stage
    uint32_t  seed = 1;
    float     scale = 1.0f;
    const char* member = nullptr;        // one of the townsfolk by name, for a uniform
    float     travel = 0.0f, speed = 0.0f;
    float     level = 0.0f;              // how far a throw, a swing, a digging stroke has got: 0..1
    float     settle = 1.0f;             // 0 still walking up .. 1 in the pose
    Vec3      hold;                      // body space: a rope's end, what is aimed or looked at
    FolkFit   fit;
};
struct EventPuff  { Vec3 pos, vel; float size = 1.0f, alpha = 0.3f; bool wet = false; float rnd = 0.0f; };
struct EventLight { Vec3 pos, color = Vec3(1, .85f, .6f); float power = 120.0f, range = 14.0f; Vec3 dir; float outerDeg = 0.0f; };       // outerDeg 0: all round
struct EventNoise { CityVoiceKind kind = CityVoiceKind::Murmur; int variant = 0; Vec3 pos; float gain = 1.0f; uint32_t id = 0; };
struct EventBang  { Vec3 pos; float size = 1.0f, age = 0.0f; uint32_t id = 0; };                       // a shell has burst `age` seconds ago; play each id once
struct EventSolid { Vec3 centre, half; };                                                       // boxes along the axes
struct EventGate  { Vec3 pos, fwd; float halfWidth = 7.0f; };                                    // across a road: nobody drives through
struct EventWagon { WagonKind kind = WagonKind::BoxLorry; int look = 0; WagonState state; };
struct EventSpot  { Vec3 pos; float radius = 1.6f; bool on = true; };                             // where the player does something

struct EventScene {
    std::vector<EventPerson> people;
    std::vector<EventPiece>  things;
    std::vector<EventWagon>  wagons;
    std::vector<EventPuff>   puffs;
    std::vector<EventLight>  lights;
    std::vector<EventNoise>  noise;
    std::vector<EventBang>   bangs;
    std::vector<EventSolid>  solids;
    std::vector<NyRect>      dark;       // no current here: lamps and windows out
    float                    snow = 0.0f; // the day wants snow, 0..1
    void clear();
};

struct EventPlayState {
    int      got = 0;                    // spots done, crates brought, right moments
    uint32_t mask = 0;                   // which spots
    float    held = 0.0f;                // seconds on this one, or in all
    float    since = 1e6f;               // seconds since the last thing was done
    bool     carrying = false, done = false, paid = false;
    float    share(const EventInfo& i) const;      // 0..1
};

// Another way in for a wedding guest's look or a marathon's crowd: somebody with a place.
struct EventStander { Vec3 at, from; float yaw = 0.0f; uint32_t seed = 1; bool walks = false; };

// A place an event can be held at, worked out once: which roads it shuts, where people fit.
struct EventSite {
    CityEventKind kind = CityEventKind::Parade;
    char   name[64] = "";
    Vec3   at;                           // the middle, on the ground
    float  yaw = 0.0f;                   // local z; always along an axis of the city
    float  length = 0.0f, wide = 0.0f;   // half extents: along z, and of the free floor along x
    NyRect area;
    std::vector<int>       links;        // shut, the dead ends beside them too
    std::vector<EventGate> gates;
    std::vector<EventStander> crowd;     // on pavements, lined up along z
    std::vector<Vec3>      marks;        // the kind's own: windows, valves, a roof
    float  high = 0.0f;                  // the kind's own: a roof's height, a stair's foot
    bool   good = false;
    Vec3 fwd() const { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
    Vec3 right() const { return Vec3(std::cos(yaw), 0, -std::sin(yaw)); }
    Vec3 p(float x, float y, float z) const { return at + right() * x + fwd() * z + Vec3(0, y, 0); }
};

// The town, for whoever has to find a free spot in it.
class EventGround {
public:
    void init(const NewYork& city, const RoadNet& net, const StandTops& tops, const NyDetail* detail);
    // Highest floor within a step of y; -1e9 when there is none.
    float floor(float x, float z, float y) const;
    // A body of radius r fits here with its feet at p.y.
    bool  free(const Vec3& p, float r = 0.3f) const;
    bool  line(const Vec3& a, const Vec3& b, float r = 0.3f) const;
    bool  settle(Vec3& p, float r, float within) const;
    // Nothing upright (a trunk, a lamp post) within r of p.
    bool  noPost(const Vec3& p, float r) const;
    // Inside anything solid, or under it.
    bool  blocked(const Vec3& p) const { return m_tops->wallBetween(p.x, p.z, p.x, p.z, p.y); }
    const NewYork&   city() const { return *m_city; }
    const RoadNet&   net() const { return *m_net; }
    const StandTops& tops() const { return *m_tops; }
private:
    const NewYork* m_city = nullptr;
    const RoadNet* m_net = nullptr;
    const StandTops* m_tops = nullptr;
    struct Post { float x, z, r; };                    // trees, lamps, hydrants: no solid of their own
    std::vector<std::vector<Post>> m_posts;
    static constexpr float kCell = 8.0f;
    static size_t hash(int x, int z) { return ((uint32_t)x * 73856093u ^ (uint32_t)z * 19349663u) & 4095u; }
    void post(const Vec3& p, float r);
};

struct EventFeed {
    int    day = -1;                     // -1: the director counts midnights itself
    float  hour = 12.0f;
    float  hourSeconds = 40.0f;          // how long an hour of the game takes
    double seconds = 0.0;                // the movers' clock
    Vec3   eye, player, aim = Vec3(0, 0, 1);
    bool   afoot = true;
    bool   press = false, held = false;  // F, this frame and still down
    Vec3   wind;                         // m/s
    float  rain = 0.0f;                  // 0..1
};
struct EventMark { Vec3 pos; const char* name; int number; bool open; };      // for the map; open: the roads are shut already

class CityEvents {
public:
    void init(const NewYork& city, const RoadNet& net, const StandTops& tops, const NyDetail* detail, uint32_t seed = 0xE7E7u);

    // The calendar: the same day, the same events.
    std::vector<EventPlan> dayPlan(int day) const;
    const std::vector<EventSite>& sites() const { return m_sites; }
    const EventSite& site(const EventPlan& p) const { return m_sites[(size_t)p.site]; }

    void update(const EventFeed& f, float dt);
    int  day() const { return m_day; }
    const std::vector<EventPlan>& today() const { return m_today; }
    const EventScene& scene() const { return m_scene; }
    // Links nobody may turn into now, sorted, and the gates across them, all over town.
    const std::vector<int>& closed() const { return m_closed; }
    const std::vector<EventGate>& gates() const { return m_gates; }
    bool isClosed(int link) const;
    void marks(std::vector<EventMark>& out) const;

    // "F  hold a rope of the balloon". False: nothing to do here.
    bool offer(char* out, int n) const;
    int  takeReward() { const int r = m_reward; m_reward = 0; return r; }        // dollars, once
    // Something to tell the player: that an event is on, that it went well. One at a time.
    bool notice(char* out, int n);
    // How the player is getting on in the event near him; nullptr when in none.
    const EventPlan* here() const { return m_here >= 0 ? &m_today[(size_t)m_here] : nullptr; }
    const EventPlayState& play(int number) const;
    const std::vector<EventSpot>& spots() const { return m_spots; }              // of the event he is in

    std::string save() const;
    bool load(const std::string& text);
    void setDay(int day);

    // For a test, a menu, a picture: today this one, running from `hour`.
    bool force(CityEventKind k, float hour, int which = 0);
    // One event's scene at a moment, whatever the clock says; `spots` and `beat` as the game sees them.
    void stage(const EventPlan& p, const EventFeed& f, const EventPlayState& play, EventScene& out,
               std::vector<EventSpot>* spots = nullptr, float* beat = nullptr, Vec3* aim = nullptr) const;

    float reach = 330.0f;                // nothing of an event further off is made, but what flies

private:
    bool clash(const EventSite& a, const EventSite& b) const;
    void playOn(const EventFeed& f, float dt);
    void say(const char* text);
    EventPlayState& state(int number);

    EventGround m_ground;
    std::vector<EventSite> m_sites, m_plan;             // where they are; the same on the flat plan, for the stages
    std::vector<int> m_byKind[kCityEventKinds];
    uint32_t m_seed = 1;
    int   m_day = 0, m_here = -1, m_reward = 0;
    float m_hourWas = -1.0f;
    bool  m_forced = false;
    std::vector<EventPlan> m_today;
    std::vector<EventPhase> m_phase;
    struct Kept { int number; EventPlayState s; };
    std::vector<Kept> m_kept;
    EventScene m_scene;
    std::vector<int> m_closed;
    std::vector<EventGate> m_gates;
    std::vector<EventSpot> m_spots;
    Vec3  m_playerAt;
    float m_beat = 0.0f, m_beatWas = 0.0f;
    bool  m_inTake = false;
    Vec3  m_aim;
    std::vector<std::string> m_say;
};

} // namespace pm
