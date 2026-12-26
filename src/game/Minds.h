// =============================================================================
//  Minds.h - what the people on the pavements are about.
//
//  Folk (Folk.h) can show somebody who stands, sits or walks. Here is why they do:
//  each has a place to go and a reason, and does on the way what one does: waits for
//  the light or does not, buys a coffee, looks into a window, meets a friend, holds a
//  door, sits down when the feet ache. They come out of doors and up from the subway,
//  and that is where they go in the end.
//
//      MindsNet       the ground: stretches of pavement, crossings, paths; the way there
//      MindsPlaces    what there is to go to: doors, stairs, stops, benches, stalls
//      MindsRegulars  two hundred people with a name who have their hours
//      MindsPlan      who is out at this hour, and what they are up to
//      MindsActs      doing it: doors, stairs, queues, benches, buses
//      MindsCompany   two and more: side by side, waiting, meeting, helping, quarrelling
//      MindsMove      steering, kerbs, lights, gaps in the traffic
//      MindsPose      the gestures FolkPose has not: waving, shaking hands, pushing a pram
//      MindsFolk      how Folk shows them
//
//      minds.init(city, roads, walk, tops, detail, &fleet);
//      each frame:  minds.update(feed, dt);
//                   ... minds.bodies() ...
//
//  Who has the last word: Chatter tells people what to do when something happens to them
//  (ChatOrder). Such an order comes in as a MindBid and goes before everything here; it
//  is carried out by the same legs, and when it is over they take up what they were at.
//  Minds itself never reacts to the player but by making way.
//
//  Near the eye everybody thinks ten times a second; far off three times; past the
//  reach they only get on along their way, and past kKeep they are forgotten - but for
//  the regulars, whose day goes on by the clock.
//
//  Metres, seconds, hours 0..24. +z north, a yaw of 0 looks there.
//
//  relief: what comes in and what goes out has its true height. In between - net, places,
//  MindPerson - all is on the flat plan, y over one's own ground: update() lowers the feed,
//  show() lifts the bodies, and so no plan or path has to know of a hill.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "FolkBody.h"
#include "FolkPose.h"
#include "MindsNet.h"
#include "MindsPlaces.h"

namespace pm {

class NewYork;
class RoadNet;
class CityFleet;
class MindsRegulars;
class SoulLegs;
struct NyDetail;

// ---- what comes in -------------------------------------------------------------------
// Of cars only x and z are asked.
struct MindCar { Vec3 pos, vel, fwd = Vec3(0, 0, 1); float halfLength = 2.2f, halfWidth = 0.9f; };
struct MindBus { int id = 0, line = 0; Vec3 pos, fwd = Vec3(0, 0, 1), door; bool doors = false; float wait = 0.0f; };     // door: on the road beside it, kerb side
enum class MindLure : uint8_t { Music = 0, Accident, Show, Event };
struct MindSight { Vec3 pos; float room = 1.5f, reach = 20.0f, pull = 0.5f; MindLure kind = MindLure::Event; uint32_t id = 1; };       // room: nobody comes nearer
struct MindKeep { Vec3 at; float radius = 1.0f; };

// What Chatter has told somebody to do, or anybody else who may.
enum class MindBidding : uint8_t { None = 0, Look, Stop, StepAside, Hurry, Flee, Duck, HandsUp, Call, Film, Gather, HelpUp, Listen };
struct MindBid {
    uint32_t key = 0, life = 0;
    MindBidding what = MindBidding::None;
    Vec3     target;
    float    seconds = 0.0f, pace = 1.0f, room = 0.0f;
    double   since = 0.0;
    uint32_t number = 0;
};

struct MindFeed {
    Vec3   eye, fwd = Vec3(0, 0, 1);
    float  cosView = 0.50f;                    // the cosine of half the picture's diagonal, or less
    Vec3   player, playerVel;                  // his feet
    bool   afoot = true;                       // false: nobody makes way for him
    float  hour = 12.0f;
    int    day = 0;                            // 0 is a Monday
    double seconds = 0.0;                      // never runs back
    float  rain = 0.0f, degrees = 16.0f;
    // Any of these may be null. Without cars nobody crosses against the light.
    const std::vector<MindCar>*   cars = nullptr;
    const std::vector<MindBus>*   buses = nullptr;
    const std::vector<MindSight>* sights = nullptr;
    const std::vector<MindKeep>*  keeps = nullptr;             // somebody else's ground: a scene, a chess game
    const std::vector<MindBid>*   bids = nullptr;
};

// ---- what goes out ----------------------------------------------------------------------
enum class MindRole : uint8_t { Resident = 0, Office, Worker, Shopper, Parent, Pupil, Nanny, Couple, Friends, Tourist, Jogger, DogWalker, Courier, Elder, Owl, Idler, Count };
const char* mindRoleName(MindRole r);

// Things done with the body that FolkAct has no word for. Standing unless it says otherwise.
enum class MindGesture : uint8_t {
    None = 0, Wave, Shake, Hug, Smoke, Point, Tip, Hail, Scold, HoldDoor, Watch, Crouch, Beckon, Nod, Map,
    Duck, HandsUp, Bend, Lift,
    Run, HoldHand, Pram, Lead, Umbrella,                       // on the move, or standing in the middle of it
    Count
};
const char* mindGestureName(MindGesture g);

struct MindBody {
    uint32_t key = 0, life = 0;
    uint32_t seed = 1;                         // their looks: the same for good
    MindRole role = MindRole::Resident;
    bool     woman = false, child = false, old = false;
    float    scale = 1.0f;                     // stature, as FolkWho::scale
    Vec3     pos, vel;
    float    yaw = 0.0f, speed = 0.0f;
    bool     walks = true;                     // on their feet and free to go: FolkFeet and folkWalk; else `act`
    FolkAct  act = FolkAct::Stand;
    FolkFit  fit;
    FolkCarry carry = FolkCarry::Free;
    MindGesture gesture = MindGesture::None;
    float    since = 0.0f;                     // seconds into the act or the gesture
    bool     looks = false;
    Vec3     look;                             // a point in the world
    uint32_t pair = 0;                         // two who are at one thing share it
    int      part = 0;                         // ... and are 0 and 1
    uint32_t hand = 0;                         // who is held by the hand, or shaken by it: their key
    uint32_t mate = 0;                         // who they are at it with, hand in hand or not
    bool     dog = false;                      // on a lead
    int      bags = 0;                         // shopping, in the other hand
    bool     steps = false;                    // on stairs or a stoop: the floor is not level
    Vec3     slope;                            // ... but rises by so much for a metre north and one east
    float    land = 0.0f;                      // the ground they are on, within pos.y
    Vec3     hill;                             // ... and how it rises for a metre north and one east; none in a house
    float    away = 0.0f;                      // from the eye
    int      number = -1;                      // of a regular; MindsRegulars has the name
    int      soul = -1;                        // of a resident; Souls knows the rest
    int      nook = -1;                        // the doorway they stand in out of the rain, with whoever else is there
};
// A door somebody is at, for whoever can swing it.
struct MindDoor { Vec3 at; float yaw = 0.0f, open = 0.0f; int place = -1; };

// ---- in between -----------------------------------------------------------------------------
enum class MindDo : uint8_t { Go = 0, Round, Enter, Leave, Down, Up, Queue, Sit, Stay, Bus, Meet };
const char* mindDoName(MindDo d);
struct MindTask {
    MindDo  what = MindDo::Go;
    int     place = -1;
    float   secs = 0.0f;                       // how long: inside, on the bench, at the window
    float   metres = 0.0f;                     // Round
    FolkAct act = FolkAct::Stand;
    MindGesture gesture = MindGesture::None;
    bool    last = false;                      // and is not seen again
    bool    buys = false;                      // one more bag, or a cup
};
// Between two parts of a plan: something came up.
enum class MindAside : uint8_t { None = 0, Greet, Ask, Tell, Watch, Tip, Help, Shelter, Hold, Quarrel, Sniff, Pause };

struct MindPerson {
    uint32_t key = 0, life = 0, seed = 1, looks = 1;
    MindRole role = MindRole::Resident;
    int      number = -1;                      // of a regular
    int      soul = -1;                        // of a resident (SoulLegs)
    int      stint = -1;                       // ... and which part of the day they are at
    bool     woman = false, child = false, old = false, umbrella = false, late = false;
    float    scale = 1.0f, pace = 1.4f, nerve = 0.5f, nosy = 0.5f, lane = 0.6f;
    int      bags = 0;
    FolkCarry carry = FolkCarry::Free;
    bool     pram = false, dog = false;

    std::vector<MindTask> plan;
    int      step = 0, phase = 0;
    float    clock = 0.0f;                     // seconds in this phase
    float    waited = 0.0f;                    // at the kerb

    // where, on the plan
    Vec3     pos, vel, want;                   // want: the velocity last decided on
    float    yaw = 0.0f, face = 0.0f;
    bool     faces = false;                    // turn to `face` rather than the way they go
    bool     hidden = false;                   // behind a door
    int      stair = -1;                       // the stairs they are on, and which way
    bool     stairDown = false;
    bool     steps = false, loose = false;     // loose: off the pavement with good reason
    std::vector<MindLeg> way;
    int      leg = 0;
    float    s = 0.0f;                         // on that leg's stretch
    int      cross = -1;                       // the crossing they are on
    int      block = -1;
    MindSpotOn goal;
    // how
    float    speed = 0.0f;                     // what they would like to go at now
    bool     straight = false;                 // to `target`, not along the way
    Vec3     target;
    float    owed = 0.0f;                      // seconds not yet lived through
    float    think = 0.0f, notice = 0.0f, stuck = 0.0f, dodge = 0.0f, age = 0.0f, still = 0.0f;
    bool     kerb = false, runs = false;       // waits for the light; hurries over
    float    away = 0.0f;
    bool     seen = false;

    FolkAct  act = FolkAct::Stand;
    FolkFit  fit;
    MindGesture gesture = MindGesture::None;
    bool     posed = false;                    // `act` counts, not the feet
    float    since = 0.0f;
    bool     looking = false;
    Vec3     look;
    float    lookLeft = 0.0f;

    int      claim = -1, slot = 0;             // a place held: its number, and which in the line
    int      inside = -1;                      // behind which door, while hidden
    // company
    uint32_t boss = 0;
    int      rank = 0;                         // 1.. behind him
    std::vector<uint32_t> crew;                // the boss knows them all
    float    single = 0.0f;                    // one behind the other for so much longer
    uint32_t pair = 0, hand = 0;
    int      part = 0;
    uint32_t tryst = 0;                        // whom they have arranged to meet
    // what came up
    MindAside aside = MindAside::None;
    uint32_t other = 0;
    int      beat = 0;                         // where in it
    float    left = 0.0f, tick = 0.0f;
    Vec3     spot;
    float    bearing = 0.0f;                   // the way to face there
    float    quiet = 0.0f;                     // not to be stopped again for so long
    uint32_t tipped = 0;                       // the sight they have been at
    MindBid  bid;
    uint32_t bidDone = 0;
    uint32_t rng = 1;
    const char* doing = "";

    float roll() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; }
    const MindTask* task() const { return step < (int)plan.size() ? &plan[(size_t)step] : nullptr; }
};

class Minds {
public:
    static constexpr float kKeep = 178.0f;     // metres from the eye they are remembered to
    int   cap = 320;                           // seen at once
    float reach = 125.0f;                      // nobody further is shown
    float farOff = 85.0f;                      // whoever appears this far off is not noticed

    Minds();
    ~Minds();
    // The city is whole: its solids are added, `tops` and `walk` are made. `fleet` may be null.
    void init(const NewYork& city, const RoadNet& roads, WalkNet& walk, const StandTops& tops, const NyDetail& detail, const CityFleet* fleet, uint32_t seed = 0x313D5u);
    void update(const MindFeed& f, float dt);
    void refill() { m_fresh = true; }
    // The residents: from now on most of those one sees are some of them. May be null.
    void setLegs(SoulLegs* l) { m_legs = l; m_fresh = true; }

    const std::vector<MindBody>& bodies() const { return m_bodies; }
    const std::vector<MindDoor>& doors() const { return m_doors; }
    // Everybody who is in the road now, shown or not: whoever drives has to brake for them.
    struct InRoad { Vec3 pos, vel; uint32_t key; };
    const std::vector<InRoad>& inRoad() const { return m_inRoad; }
    const MindsNet&      net() const { return m_net; }
    const MindsPlaces&   places() const { return m_places; }
    const MindsRegulars& regulars() const { return *m_regulars; }
    // A name for whoever has one; else null.
    const char* nameOf(uint32_t key) const;
    // How many there should be here now.
    int   wanted() const { return m_target; }
    float ground() const { return m_ground; }                  // metres of pavement round here, each by how busy it is

    // For tests: everybody, hidden ones too, and on the plan.
    const std::vector<std::unique_ptr<MindPerson>>& people() const { return m_people; }
    struct Counts {
        long long born = 0, doorsIn = 0, doorsOut = 0, stairsIn = 0, stairsOut = 0, rides = 0, alights = 0, bought = 0, sat = 0, greets = 0, asks = 0, tips = 0,
                  holds = 0, helps = 0, quarrels = 0, crossings = 0, jaywalks = 0, meets = 0, arrivals = 0, lost = 0, forgotten = 0, photos = 0, smokes = 0, windows = 0, shelters = 0, bids = 0, regulars = 0;
    } counts;
    struct Cost { double think = 0, move = 0, people = 0; int thought = 0, sampled = 0; } cost;       // seconds, of the last update

private:
    friend class MindsRegulars;
    friend class SoulLegs;
    // --- Minds.cpp
    void  populate(float dt);
    bool  looked(const Vec3& p) const;
    float share(float hour, float rain) const;
    void  crowdHere();
    MindPerson* born(MindRole role, uint32_t seed);
    void  dress(MindPerson& p) const;
    bool  arrive(uint32_t n);                                  // somebody new, with company if they have any
    bool  startAt(MindPerson& p, bool fresh);
    void  setOff(MindPerson& p);
    bool  arrange(MindPerson& p, uint32_t seed);               // a meeting with somebody who comes from elsewhere
    void  forget(MindPerson& p);
    void  sweep();
    void  sort();
    void  show();
    int   doorOf(const MindPerson& p) const;                   // the one they are going through, or -1
    void  ground(const MindPerson& p, MindBody& b) const;      // relief: its height under them, and its slope
    MindPerson* find(uint32_t key) const { const auto i = m_by.find(key); return i == m_by.end() ? nullptr : i->second; }
    static int cellOf(float x, float z) { return ((int)std::floor(x * 0.25f) & 63) * 64 + ((int)std::floor(z * 0.25f) & 63); }
    template <class F> void nearTo(const Vec3& p, F f) const {
        for (int i = -1; i <= 1; ++i) for (int k = -1; k <= 1; ++k)
            for (int n : m_cells[(size_t)cellOf(p.x + 4.0f * (float)i, p.z + 4.0f * (float)k)]) f(*m_people[(size_t)n]);
    }
    // --- MindsPlan.cpp
    MindRole roleNow(uint32_t n) const;
    bool  plan(MindPerson& p, int from);                       // from: the place they are at; its door is the first step
    void  goTo(MindPerson& p, int place, float secs = 0.0f);   // the walk and what is done there
    int   home(MindPerson& p, const Vec3& from, uint32_t n) const;       // a last place
    int   some(MindPlace k, const Vec3& at, float least, float most, uint32_t n) const;
    // --- MindsActs.cpp
    void  act(MindPerson& p, float dt);
    void  next(MindPerson& p);
    void  skip(MindPerson& p) { next(p); }
    bool  begin(MindPerson& p, const MindSpotOn& to);          // a way there
    bool  walkTo(MindPerson& p, const Vec3& at, float speed, float within = 0.22f);       // straight; true: there
    bool  onWay(MindPerson& p);                                // true: at its end
    void  stand(MindPerson& p, float yaw, FolkAct a, MindGesture g = MindGesture::None);
    void  doEnter(MindPerson& p, const MindTask& t);
    void  doLeave(MindPerson& p, const MindTask& t);
    bool  askHelp(MindPerson& p);
    void  doStairs(MindPerson& p, const MindTask& t, bool down);
    void  doQueue(MindPerson& p, const MindTask& t);
    void  doSit(MindPerson& p, const MindTask& t);
    void  doStay(MindPerson& p, const MindTask& t);
    void  doBus(MindPerson& p, const MindTask& t);
    void  doMeet(MindPerson& p, const MindTask& t);
    void  doBid(MindPerson& p, float dt);
    void  hide(MindPerson& p);
    bool  claim(MindPerson& p, int place, int slot);
    void  release(MindPerson& p);
    int   holder(int place, int slot) const { const auto i = m_held.find((uint64_t)(uint32_t)place << 8 | (uint32_t)slot); return i == m_held.end() ? 0 : (int)i->second; }
    void  swing(int place);
    void  alight(const MindBus& b, int place);
    FolkAct idle(const MindPerson& p, uint32_t n) const;
    // --- MindsCompany.cpp
    void  follow(MindPerson& p, MindPerson& boss, float dt);
    void  company(MindPerson& p);                              // boss: who is with him, does he wait
    bool  gathered(const MindPerson& p, float within) const;
    void  meetings(float dt);
    void  doAside(MindPerson& p, float dt);
    void  endAside(MindPerson& p);
    void  startAside(MindPerson& p, MindAside a, uint32_t other, float secs);
    bool  canStop(const MindPerson& p) const;
    void  notice(MindPerson& p);
    // --- MindsMove.cpp
    void  steer(MindPerson& p);
    void  move(MindPerson& p, float dt);
    void  followWay(MindPerson& p, Vec3& aim, float& speed);
    bool  mayCross(const MindPerson& p, const MindStrip& w, float metres, bool& run);
    bool  gap(const Vec3& a, const Vec3& b, float speed, float extra, float seconds = 99.0f) const;
    void  keepOn(MindPerson& p, Vec3& q) const;
    bool  keptOut(const Vec3& q, float r, Vec3* out = nullptr) const;

    MindFeed m_f;                                              // on the plan
    Vec3     m_eye;                                            // the real one
    std::vector<MindBus>   m_buses;                            // relief: lowered copies, on a hill only
    std::vector<MindSight> m_sights;
    std::vector<MindKeep>  m_keeps;
    float    m_dt = 0.016f;
    MindsNet m_net;
    MindsPlaces m_places;
    std::unique_ptr<MindsRegulars> m_regulars;
    SoulLegs* m_legs = nullptr;
    const RoadNet* m_roads = nullptr;
    WalkNet* m_walk = nullptr;
    const StandTops* m_tops = nullptr;
    uint32_t m_seed = 1, m_next = 1, m_frame = 0;
    std::vector<std::unique_ptr<MindPerson>> m_people;
    std::unordered_map<uint32_t, MindPerson*> m_by;
    std::unordered_map<uint64_t, uint32_t> m_held;             // place and slot -> whose
    std::vector<std::vector<int>> m_cells;
    std::vector<int> m_used;
    std::vector<MindBody> m_bodies;
    std::vector<MindDoor> m_doors;
    std::vector<InRoad> m_inRoad;
    std::unordered_map<int, double> m_doorAt;                  // when last somebody came out of it
    std::unordered_map<int, double> m_busAt;                   // when last people got off a bus
    // where we are
    std::vector<int> m_near;                                   // stretches within the reach
    std::vector<int> m_here[kMindPlaces];                      // places within it
    float    m_ground = 0.0f;                                  // how much pavement, by how busy it is
    Vec3     m_hereAt = Vec3(1e6f, 0, 0), m_eyeWas;
    float    m_hourWas = -1.0f, m_people_t = 0.0f, m_meet_t = 0.0f, m_day_t = 0.0f;
    int      m_target = 0, m_shown = 0;
    bool     m_fresh = true;
};

} // namespace pm
