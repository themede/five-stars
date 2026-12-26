// =============================================================================
//  NySeasonsLife.h - who is out in the streets because of the season, and what they do.
//
//  NySeasons hangs the lanterns; here are the people under them. Two sorts:
//    - whoever belongs to one thing: a buyer at a stall, a child before a shop window, a
//      man digging out his car. A table (NySeasonsLifeCast.cpp) says who stands where by
//      what, at which hours; the things come and go with the date, and they with them;
//    - whoever makes a show: skaters, singers, the dragon and its bearers, the crowd under
//      the ball, children from door to door. These are functions of the hour.
//
//  Nobody appears or goes in the player's sight: a change of hour waits until he looks
//  elsewhere. All of it is data - people with poses, things, lamps, puffs, noises, boxes -
//  and NySeasonsLifeDraw.h makes models and bodies of it.
//
//  The player can join in. F skates, builds a snowman, throws snowballs, buys a fir and
//  carries it home, throws the great tree's switch, takes a pole of the dragon, asks for
//  sweets at a door, holds the ladder. While ride().on his body is moved and posed here.
//
//      life.init(seasons, city, net, tops, &detail);          // after seasons.init, before the parts are emptied
//      each frame:  life.update(seasons, feed, dt);           // after seasons.update
//                   scene(), ride(), offer(), notice(), takeMoney(), speech()
//
//  relief: the feed comes from the world and what is given out is in it. In between, and in
//  the save, everything is on the flat plan of NySeasons; see raise().
//
//  Units: metres, seconds, hours 0..24, days as in NySeasons.h.
// =============================================================================
#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "CityEvents.h"
#include "../world/NySeasons.h"
#include "../world/NySeasonsThings.h"

namespace pm {

// Poses of their own, beside those of the folk and the events.
enum class SeasonPose : uint8_t {
    None = 0, // the body as EventPerson has it
    // ---- the arms, over legs that stand or walk ----
    Hold,
    HoldBoth,
    HoldLow,
    HoldUp,
    WaveUp,
    Shoulder,
    Sing,
    Conduct,
    Blow,
    Drum,
    Cymbals,
    Pole,
    LionHead,
    Point,
    Toast,
    Ring,
    KiteString,
    Umbrella,
    PushCart,
    Knock,
    Squirt,
    Paint,
    // ---- all of the body ----
    Skate,
    SkateBack,
    Spin,
    Learn,
    Fallen,
    Shovel,
    Rake,
    Sweep,
    BrushCar,
    Roll,
    Pat,
    Scoop,
    Throw,
    Climb,
    Steady,
    Sled,
    Tow,
    LionBack,
    Splash,
    Leap,
    Lever,
    Piano,
    SitGround,
    Lace,
    DriveIce,
    Count
};
enum class SeasonDress : uint8_t { ByWeather = 0, Thick, Light };

struct SeasonPerson {
    EventPerson body;                                        // where, which way, whose clothes; legs that walk
    SeasonPose  pose = SeasonPose::None;
    SeasonDress dress = SeasonDress::ByWeather;
    SeasonThing hand = SeasonThing::Count, other = SeasonThing::Count;        // right, left
    SeasonThing hat = SeasonThing::Count, cloak = SeasonThing::Count;
    bool        skates = false, child = false;
    float       k = 0.0f;                                    // how far a stroke, a throw, a stage has got, 0..1
    float       lean = 0.0f;                                 // into a bend, + right
    Vec3        aim;                                         // body space, metres: a pole's end, what is looked at
    uint32_t    id = 0;
    uint8_t     talk = 255;                                  // which lines they may say (a SeasonSet), 255 none
};
// The body at a moment. `held`: in hands and on heads, in body space.
void seasonPose(const SeasonPerson& p, double seconds, FolkPose& out, std::vector<EventPiece>& events, std::vector<SeasonPieceAt>& held);
bool seasonPoseWhole(SeasonPose p);

struct SeasonScene {
    std::vector<SeasonPerson>  people;
    std::vector<SeasonPieceAt> things;
    std::vector<EventPiece>    pieces;                       // things the events have already: rice, snowballs, bursts
    std::vector<EventPuff>     puffs;
    std::vector<EventLight>    lights;
    std::vector<EventNoise>    noise;
    std::vector<EventBang>     bangs;
    std::vector<EventSolid>    solids;
    void clear();
};
struct SeasonSpeech { std::string text; Vec3 pos; float left = 0.0f; };
// The player's body is moved and posed here while `on`.
struct SeasonRide {
    bool         on = false;
    bool         holds = false;                              // only the pose: he may not walk, but stays where he is
    Vec3         pos;
    float        yaw = 0.0f, speed = 0.0f;
    SeasonPerson body;
};
struct SeasonMark { Vec3 pos; const char* name; };           // for the map

struct SeasonLifeFeed {
    int    day = 0;
    float  hour = 12.0f, hourSeconds = 40.0f;                // how long an hour of the game takes
    double seconds = 0.0;                                    // the movers' clock
    Vec3   eye, fwd = Vec3(0, 0, 1);
    float  cosView = 0.5f;
    Vec3   player, aim = Vec3(0, 0, 1);
    float  yaw = 0.0f;                                       // the player's
    Vec3   move;                                             // where his keys push, world, 0..1 long
    bool   afoot = true, press = false, held = false;        // F, this frame and still down
    int    cash = 1000;
    bool   hasHome = false;
    Vec3   home;                                             // before his own door, on the ground
    float  rain = 0.0f;
};

enum class SeasonPlay : uint8_t { None = 0, Skate, Snowman, Snowball, BuyFir, SetFir, Switch, Pole, Treat, Ladder, LeaveIce, LeavePole };

struct LifeStage;                                            // NySeasonsLifeStage.h
class NySeasonsLife {
public:
    const class SeasonCarSnow* cars = nullptr;       // who sweeps snow off a roof: nobody without it
    void init(const NySeasons& seasons, const NewYork& city, const RoadNet& net, const StandTops& tops, const NyDetail* detail,
              uint32_t seed = 0x5EA50u);
    void update(NySeasons& seasons, const SeasonLifeFeed& f, float dt);

    const SeasonScene& scene() const { return m_scene; }
    const SeasonRide&  ride() const { return m_shown; }
    // "F  hire skates, $6". False: nothing to do here.
    bool offer(char* out, int n) const;
    int  takeMoney() { const int m = m_money; m_money = 0; return m; }      // dollars, negative when he pays
    bool notice(char* out, int n);
    const std::vector<SeasonSpeech>& speech() const { return m_speech; }
    void marks(std::vector<SeasonMark>& out) const;
    bool carryingFir() const { return m_fir == 1; }
    int  snowmen() const { return (int)m_men.size(); }
    int  sweets() const { return m_sweets; }
    // For the save's sake and for whoever draws him: what is in his hand or on his shoulder.
    SeasonThing carries() const { return m_fir == 1 ? SeasonThing::FirNetted : SeasonThing::Count; }
    int  laps() const { return m_laps; }

    std::string save() const;
    bool        load(const std::string& text);

    // ---- for tests ----
    SeasonPlay offered() const { return m_offer; }
    float      ballHeight(int day, float hour) const;        // over the foot of the mast; negative: there is none
    const EventGround& ground() const { return m_ground; }

private:
    friend struct LifeStage;
    struct Actor {                                           // one row of the table by one place, near
        int   place = -1, row = -1;
        Vec3  at;
        float yaw = 0.0f;
        uint32_t id = 0;
        bool  stays = true;                                  // false: the thing has gone, and this one goes when nobody looks
    };
    struct Here {
        bool on = false;
        int8_t fits = -1;
        float y = 0.0f;
        uint32_t seen = 0;
    }; // who is there, whatever the hour says, until nobody looks
    struct Man { Vec3 at; float yaw = 0.0f, size = 1.0f; int parts = 0; float grow = 0.0f, melt = 0.0f; uint32_t seed = 1; };
    struct Flake { Vec3 at, vel; float age = 0.0f; bool mine = true, live = false; };
    struct Round {
        std::vector<int> doors;
        std::vector<Vec3> at;
        std::vector<float> yaw;
        uint32_t seed = 1;
    }; // the way of a group on the pumpkins' night

    void gather(const NySeasons& s, const SeasonLifeFeed& f);
    void rounds(const NySeasons& s);
    void play(NySeasons& s, LifeStage& st, float dt);
    void choose(const NySeasons& s, LifeStage& st);
    void skate(LifeStage& st, float dt);
    void balls(LifeStage& st, float dt);
    void raise();                                            // relief: the scene and the ride, from the plan to the world
    void talk(const SeasonLifeFeed& f, float dt);
    void tell(const char* text);

    EventGround m_ground;
    const NewYork* m_city = nullptr;
    uint32_t    m_seed = 1, m_frame = 0;
    SeasonScene m_scene;
    SeasonSquares m_squares;
    std::vector<Actor> m_actors;
    std::unordered_map<uint32_t, Here> m_here;
    std::unordered_map<int64_t, std::vector<int>> m_grid;    // places somebody may stand by, 40 m a cell
    std::vector<Round> m_rounds;
    std::vector<int> m_singers;
    int  m_tree[2] = { -1, -1 }, m_lights[2] = { -1, -1 };
    Vec3 m_switch[2];
    Vec3 m_eye, m_worldEye;
    int  m_day = -1000000;
    float m_hour = -1.0f, m_gathered = 1e9f;
    bool m_settle = true;

    SeasonRide  m_ride, m_shown;                             // on the plan; as ride() gives it
    SeasonPlay  m_offer = SeasonPlay::None, m_work = SeasonPlay::None;      // m_work: what goes on while the key is down
    int         m_target = -1;                               // which square, place or door the offer is about
    Vec3        m_vel;                                       // on the ice
    float       m_down = 0.0f, m_round = 0.0f, m_since = 0.0f;
    int         m_laps = 0, m_money = 0, m_sweets = 0, m_fir = 0, m_firTo = -1;      // m_fir: 1 on the shoulder, 2 stands at home
    Vec3        m_firAt;
    float       m_count = -1.0f, m_lit = 1e9f;               // seconds to the lights; since them
    int         m_litSquare = -1, m_litYear[2] = { -1, -1 };
    bool        m_snowball = false;
    float       m_thrown = 1e9f, m_back = -1.0f;             // since his throw; until one is thrown back
    Vec3        m_backFrom;
    std::vector<Flake> m_flakes;
    std::vector<Man>   m_men;
    int         m_making = -1;
    std::vector<int>   m_asked;                              // doors, tonight
    bool        m_leave = false;                             // off the ice: he is put on the pavement this frame, and free the next
    float       m_best = 1e9f, m_lap = 0.0f, m_angle = 0.0f;
    float       m_ladder = 0.0f;
    int         m_ladderPlace = -1, m_forcedLights = 0;
    std::vector<std::string>  m_notices;
    std::vector<SeasonSpeech> m_speech;
    float       m_quiet = 0.0f;
    uint32_t    m_said = 0;
};

} // namespace pm
