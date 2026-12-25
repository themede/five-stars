// =============================================================================
//  Drivers.h - who sits at the wheel of the city's traffic, and how they go about it.
//
//  Traffic (Traffic.h) moves cars. Here are the people in them: a cabbie, somebody who
//  learns, somebody who looks for a street, a van that should have been there at ten.
//  Each has a kind, a temper of their own within it, a mood that a jam makes worse and
//  an open road better, a purpose, slips they make and a way of answering the player.
//
//      DriversKinds   the kinds: numbers and habits, and who drives which car when
//      Drivers        the list of them, the frame, moods, what is written about one
//      DriversRoad    among others: queues, room for somebody, thanks, horns, sirens
//      DriversSlips   what goes wrong or is a habit: stalls, wrong turns, double parking
//      DriversPlayer  what they make of the player: way, words, following him, a bump
//      DriversFoot    out of the car: the argument, the papers, the photograph
//      DriversWords   what is shouted out of a window
//      DriversTraffic between this and Traffic, once a frame (needs the hooks)
//
//      each frame:  drivers.obstacles(list);                 // what else is in the road
//                   driversSee(traffic, roads, feed.cars);
//                   drivers.update(feed, dt);  driversTell(drivers, traffic);
//                   traffic.update(...);       driversAfter(drivers, traffic, list);
//
//  Nothing here moves a car. A driver has a DriverWill, and Traffic does as much of it
//  as is safe. Everybody thinks six times a second, those near the player every frame.
//  Units: metres, seconds, m/s, hours 0..24.
// =============================================================================
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "../core/Math.h"
#include "DriversWill.h"

namespace pm {

class RoadNet;
struct TrafficObstacle;

enum class DriverKind : uint8_t {
    Cabbie = 0, LateVan, Sunday, Learner, Commuter, ShowOff, Tourist, NightOwl, Parent, Chauffeur, OnPhone, Nervous, OldHand, Weary, Tradesman,
    Salesman, Student, Music, RuleKeeper, Kindly, HailRide, Nosy, Sleepy, Hothead, Count
};
constexpr int kDriverKinds = (int)DriverKind::Count;
inline float unit01(uint32_t a) { a ^= a >> 15; a *= 2654435761u; a ^= a >> 13; a *= 3266489917u; a ^= a >> 16; return (float)(a >> 8) / 16777216.0f; }

// Which car it is, as far as it says something about who drives it.
enum class DriverCarSort : uint8_t { Plain = 0, Small, Old, Smart, Sporty, Family, Pickup, Van, Lorry, Cab, Limousine };

// What a driver is up to beyond driving. One at a time.
enum class DriverAct : uint8_t {
    None = 0,
    LetIn,              // holds a gap open for somebody
    Thank,              // the flashers twice, a hand in the window
    Stall,              // the engine has died
    Search,             // crawls along and reads the street signs
    Park,               // stands in the lane with the flashers on: a parcel, a passenger
    Gawp,               // slows to look at somebody's bad day
    WakeUp,             // the light is green, and has been for a while
    GiveWay,            // waits for the player, and waves him over
    Protest,            // horn and words at whoever is in the way
    Edge,               // creeps up to whoever is in the way, and stops again
    Round,              // goes round him
    Tail,               // after the player, close
    Shaken,             // stands a moment after a fright
    Out,                // is out of the car
    Hide,               // shots: down behind the wheel
    Bolt,               // shots: away from here
    Count
};
const char* driverActName(DriverAct a);

// The ways of one kind. Shares are 0..1; what is a number of seconds or metres says so.
struct DriverWays {
    const char* name;                    // "a cabbie"
    float often;                         // against the others, in a plain car at noon
    float from, to;                      // the hours they are mostly about
    // at the wheel
    float pace, spread;                  // of what the road allows; and how much they differ among themselves
    float gap, room, foot, late;         // DriverWill's: seconds kept, metres stood off, pull, seconds asleep at a green
    float shy;                           // metres short of the line
    float pushy;                         // Traffic's aggression: small gaps, early overtaking
    float lanes;                         // changes them: 0 never of their own will .. 1 all the time
    float reckless;                      // how many of them run a late yellow
    // towards others
    float courtesy;                      // lets somebody in
    float thanks;                        // and says so when it was done for them
    float gives;                         // stops for people who only wait at a kerb
    float patience;                      // seconds behind something that stands, before the horn
    float horn;                          // how gladly: 0 never .. 1 for anything
    float temper;                        // how soon a jam is an insult
    float nerve;                         // what it takes to frighten them
    float nosy;                          // slows down for a crash
    // slips, each a chance: at a green, at a junction, for a minute of driving
    float stall, miss, dozes, parks, forgets;          // forgets: the indicator
    float signals;                       // how early they show where they go: 0 not at all .. 1 like the book
    // when the player has hit them
    float argues, follows, flees, papers;              // gets out to it; after him; drives off; wants it in writing
    const char* habit;                   // one sentence, for the debug page
};
const DriverWays& driverWays(DriverKind k);
// Who would drive such a car at this hour. `random` 0..1.
DriverKind driverFor(DriverCarSort car, float hour, float rain, uint32_t seed);

// ---- what comes in --------------------------------------------------------------------
struct DriverCar {                       // one car of Traffic, as it is now
    uint32_t id = 0;
    DriverCarSort sort = DriverCarSort::Plain;
    Vec3     pos, fwd = Vec3(0, 0, 1);
    float    speed = 0.0f, accel = 0.0f, lateral = 0.0f;
    float    halfLength = 2.2f, halfWidth = 0.9f, high = 0.5f;            // high: of its middle over the road
    int      link = -1, dir = 0, lane = 0, lanes = 1;
    float    s = 0.0f, left = 1e9f;      // along the lane, and what is left of it
    float    limit = 13.0f;
    float    room = 0.8f;               // from its flank to where the next lane or the parked cars begin
    bool     narrow = false;            // one lane each way, and no more of it than the car needs
    int      node = -1;                  // the junction ahead
    int      turn = -2;                  // what it will do there
    bool     inJunction = false, changing = false, wrecked = false, fast = false;
    float    damage = 0.0f, blockWait = 0.0f;
    DriverSees sees;
};
struct DriverBang { Vec3 pos; float size = 1.0f; bool player = true; double at = 0.0; };      // a shot, a blast
struct DriverSiren { Vec3 pos, vel; };
struct DriverFeed {
    double seconds = 0.0;                // never runs back
    int    day = 0;
    float  hour = 12.0f, rain = 0.0f, snow = 0.0f;
    Vec3   eye;
    // The player: on his feet, or the car he is in.
    Vec3   player, playerVel, playerFwd = Vec3(0, 0, 1);
    bool   afoot = false, driving = false;             // both false: he is not in the street at all
    bool   armed = false;
    bool   honks = false;                // his horn, this frame
    float  playerHalf = 2.2f, playerWide = 0.9f;       // of his car
    int    playerId = -2, carId = -2;    // TrafficObstacle::id of his body and of his car
    std::vector<DriverCar>   cars;       // driversSee fills it
    std::vector<DriverSiren> sirens;     // engines and ambulances under way
};

// ---- what goes out ---------------------------------------------------------------------------
enum class DriverTone : uint8_t { Plain = 0, Loud, Kind, Mutter };
struct DriverSpeech {
    uint32_t id = 0;                     // of the car
    std::string text;
    DriverTone tone = DriverTone::Plain;
    Vec3     head;                       // over the window, or over whoever got out
    float    age = 0.0f, lasts = 2.5f, carry = 22.0f, away = 0.0f;
};
// Somebody who has got out. The same few things EventPerson has: DriversTraffic.h makes one of it.
enum class DriverStance : uint8_t { Walk = 0, Shout, Hips, Folded, Call, Photo, Papers, Kneel, Wave, Talk, HeadShake };
struct DriverFigure {
    uint32_t id = 0, seed = 1;
    DriverKind kind = DriverKind::Commuter;
    Vec3     pos;
    float    yaw = 0.0f, speed = 0.0f, travel = 0.0f, since = 0.0f;       // since: seconds in this stance
    DriverStance stance = DriverStance::Walk;
};
struct DriverOffer {                     // what the player can do about it, with number keys: DriversPlayer
    uint32_t id = 0;
    std::string prompt;                  // "The cabbie wants 40 dollars for the door"
    std::vector<std::string> choices;
    int      dollars = 0;
};
enum class DriverDeed : uint8_t { Paid = 0, Papers, Refused, DroveOff, CalledPolice, Struck, Forgiven };
struct DriverEnding { uint32_t id = 0; DriverDeed deed = DriverDeed::Papers; int dollars = 0; Vec3 where; };

// ---- one of them ----------------------------------------------------------------------------------
struct Driver {
    uint32_t   id = 0, seed = 1;
    DriverKind kind = DriverKind::Commuter;
    DriverCarSort car = DriverCarSort::Plain;
    // their own, from the kind and the seed
    float      pace = 1.0f, patience = 6.0f, courtesy = 0.5f, nerve = 0.5f, temper = 0.5f, reaction = 0.6f, pushy = 0.5f;
    bool       reckless = false;
    // now
    float      heat = 0.0f;              // 0 at ease .. 1 boiling
    float      fright = 0.0f, bored = 0.0f, cheer = 0.3f;
    float      stood = 0.0f;             // seconds at a stand, for whatever reason
    float      held = 0.0f;              // ... for no reason of the law
    float      flow = 1.0f;              // how it has been going lately, of what the road allows
    float      greenFor = 0.0f;          // the light ahead has been theirs for so long
    int        nodeWas = -1, linkWas = -1, dirWas = 0;
    bool       wasGreen = false, wrecked = false, close = false;
    DriverAct  act = DriverAct::None;
    float      left = 0.0f, since = 0.0f;                  // of the act
    uint32_t   other = 0;                // who it is about: a car's id
    float      honk = 0.0f, flash = 0.0f, hazard = 0.0f, honkRest = 0.0f, blink = -9.0f;       // seconds; blink -9: as Traffic has it
    int        honks = 0;                // at the same trouble
    float      chance = 1e9f;            // seconds till the next slip or whim may come
    bool       leftOn = false;           // the indicator, since the last turn
    int        leftSide = 0, leftFor = 0;                  // which one, and for how many streets more
    int        turnWas = -2;
    int        turnNode = -1, turnPick = -2, turnShow = -9;       // at that junction: this way, whatever the lamp says
    int        gawpLink = -1;
    float      inWay = 0.0f;             // seconds the player has stood in front of the bonnet
    float      crawl = 0.0f;             // ... or has crawled along in his car
    float      wallWas = 1e9f;
    float      rest = 0.0f;              // before the next word about it
    bool       hadOut = false;           // has already got out for that, or rung somebody
    int        bumps = 0;                // by the player
    float      grudge = 0.0f;            // against him
    bool       papersDone = false, blamed = false;
    double     spoke = -1e9, bumpAt = -1e9, siren = -1e9, bangAt = -1e9, waved = -1e9, missed = -1e9;
    uint32_t   rng = 1;
    DriverWill will;
    Vec3       pos, fwd;
    float      think = 0.0f;
    std::string why;                     // the last thing decided, in words
    float roll() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; }
};

class DriversWords;

class Drivers {
public:
    Drivers();
    ~Drivers();
    void init(const RoadNet* net, uint32_t seed = 0xD21Eu);
    // What Traffic is given to brake for, before update(): somebody in the road is somebody to wave over.
    void obstacles(const std::vector<TrafficObstacle>& all) { m_obs = &all; }
    void update(const DriverFeed& f, float dt);

    // ---- told by others ----
    void bang(const Vec3& pos, float size = 1.0f, bool player = true);     // a shot, a blast
    // A car of theirs and the player have met: `speed` m/s, `hard`: it was knocked off its lane. `theirs`: they drove into him.
    void bump(uint32_t car, const Vec3& at, float speed, bool hard, bool theirs);
    void crash(uint32_t a, uint32_t b, const Vec3& at, float speed);       // two of them, or one and a wall (b 0)
    void choose(int n);                                                    // the player has picked one of offer().choices

    // ---- for Traffic and for whoever draws ----
    const Driver* driver(uint32_t id) const { const auto i = m_all.find(id); return i == m_all.end() ? nullptr : &i->second; }
    const std::unordered_map<uint32_t, Driver>& all() const { return m_all; }
    const std::vector<DriverSpeech>& speech() const { return m_speech; }
    const std::vector<DriverFigure>& figures() const { return m_figures; }
    const DriverOffer* offer() const { return m_offer.id ? &m_offer : nullptr; }
    bool take(DriverEnding& e);
    // One driver on one page: who, how they feel, what they do and why.
    std::string about(uint32_t id) const;
    uint32_t nearest(const Vec3& p, float within = 30.0f) const;           // a car's id, or 0

    // Who has had to do with the player: a plate he bumped, a face that knows him. A few lines of text.
    std::string save() const;
    bool load(const std::string& text);

    bool  talkative = true;
    float bustle = 1.0f;                 // 0 no slips, no whims, no double parking .. 1 the city .. 2 a bad day
    // For tests and pictures: everybody is this kind, and this one does this now.
    int   only = -1;
    bool  make(uint32_t id, DriverAct a, float seconds);
    void  recast(uint32_t id, DriverKind k);

    struct Counts {
        long long honks = 0, letIn = 0, thanks = 0, stalls = 0, misses = 0, dozes = 0, parks = 0, gawps = 0, searches = 0, waved = 0, protests = 0, rounds = 0, tails = 0, outs = 0,
                  hides = 0, bolts = 0, papers = 0, paid = 0, droveOff = 0, words = 0, forgot = 0, yields = 0, edges = 0, photos = 0;
    } counts;

private:
    struct Lane { std::vector<int> cars; };                  // numbers in the feed, the furthest along first
    static uint32_t laneKey(int link, int dir, int lane) { return (uint32_t)(link * 16 + dir * 8 + lane); }
    // Out of the car, step by step (DriversFoot.cpp).
    struct Outing {
        uint32_t car = 0, seed = 1;
        DriverKind kind = DriverKind::Commuter;
        enum Step : uint8_t { Door = 0, Look, Near, Argue, Papers, Photo, Call, Back, In } step = Door;
        Vec3  pos, door, look;
        float yaw = 0.0f, speed = 0.0f, travel = 0.0f, clock = 0.0f, since = 0.0f;
        int   beat = 0, dollars = 0, tries = 0;
        bool  fault = false, errand = false;             // it was the player's; and: only a parcel
        uint8_t about = 0;               // 0 a dent, 1 only to say it to his face, 2 to ask whether he is all right
        bool  hard = false, settled = false, refused = false, other = false, gone = false, stood = false;      // other: with another driver, not with him
        uint32_t with = 0;               // that one's car
        DriverStance stance = DriverStance::Walk;
    };

    // --- Drivers.cpp
    Driver& meet(const DriverCar& c);
    void  mood(Driver& d, const DriverCar& c, float dt);
    void  think(Driver& d, const DriverCar& c, float dt);
    void  begin(Driver& d, DriverAct a, float seconds, const char* why, uint32_t other = 0);
    void  end(Driver& d);
    bool  free(const Driver& d) const { return d.act == DriverAct::None; }
    void  sortLanes();
    const DriverCar* carOf(uint32_t id) const { const auto i = m_at.find(id); return i == m_at.end() ? nullptr : &m_f.cars[(size_t)i->second]; }
    void  horn(Driver& d, float seconds, float rest);
    // --- DriversRoad.cpp
    void  among(Driver& d, const DriverCar& c, float dt);
    void  letIn(Driver& d, const DriverCar& c);
    void  sirens(Driver& d, const DriverCar& c);
    void  impatience(Driver& d, const DriverCar& c, float dt);
    // --- DriversSlips.cpp
    void  slips(Driver& d, const DriverCar& c, float dt);
    void  goOn(Driver& d, const DriverCar& c, float dt);                   // what an act asks of the will
    // --- DriversPlayer.cpp
    void  player(Driver& d, const DriverCar& c, float dt);
    void  shots(Driver& d, const DriverCar& c);
    int   standing(DriverAct a) const;                                     // how many do that now
    // --- DriversFoot.cpp
    void  getOut(Driver& d, const DriverCar& c, bool fault, bool hard, uint32_t with, uint8_t about = 0);
    void  place(Outing& o, const DriverCar& c) const;                      // by the door of a car that has only now stopped
    void  outings(float dt);
    bool  walkTo(Outing& o, const Vec3& to, float pace, float dt, const DriverCar& c);
    void  finish(Outing& o, DriverDeed deed, int dollars);
    // --- DriversWords.cpp
    bool  say(Driver& d, int on, DriverTone tone, float rest = 6.0f, float carry = 22.0f, const Vec3* at = nullptr);

    const RoadNet* m_net = nullptr;
    const std::vector<TrafficObstacle>* m_obs = nullptr;
    DriverFeed m_f;
    std::unordered_map<uint32_t, Driver> m_all;
    std::unordered_map<uint32_t, int> m_at;                  // id -> number in the feed
    std::unordered_map<uint32_t, Lane> m_lanes;
    std::vector<uint32_t> m_used;
    std::vector<DriverBang> m_bangs;
    std::vector<DriverSpeech> m_speech;
    std::vector<DriverFigure> m_figures;
    std::vector<DriverEnding> m_endings;
    std::vector<Outing> m_out;
    std::vector<Vec3> m_trouble;                             // wrecks and quarrels: something to look at
    std::unordered_map<uint32_t, int> m_parkedOn;            // links with somebody who stands in the lane
    DriverOffer m_offer;
    int      m_choice = -1;
    uint32_t m_seed = 1, m_frame = 0, m_rng = 1;
    double   m_spoken = -1e9, m_honked = -1e9;
    std::map<uint32_t, double> m_said;                       // line -> when
    int      m_name[3] = { 0, 0, 0 };                        // the player's: bumps paid for, bumps not paid for, kindnesses
    int      m_acts[(int)DriverAct::Count] = {};
    friend class DriversWords;
};

} // namespace pm
