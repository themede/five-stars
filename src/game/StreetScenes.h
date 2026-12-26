// =============================================================================
//  StreetScenes.h - what goes on along the pavements, every thirty metres of them.
//
//  A queue at a cart, two men and a sofa, a hat in the wind, a quarrel, a card trick:
//  small scenes of two to a dozen people who do something together. The survey finds
//  the places once: free pavement against a wall, along a kerb or at a door, with a
//  metre and a half left to walk by. Which scene is on at a place is a matter of the
//  hour, the day, the weather, the quarter and a number, so a street has its habits.
//
//  A scene is played, not looked up: its people are told every frame where to be and
//  what to do (StreetScenesFood.cpp and its neighbours), and walk there on their own
//  feet. They come up the pavement and go down it; whoever and whatever appears or
//  disappears does so unseen or far off. They step back from a player who runs at them,
//  and at a shot they duck and run. The big rare things are in CityEvents.
//
//  This knows no renderer. It fills lists; StreetScenesDraw.h makes bodies of them.
//
//      scenes.init(city, net, &detail);        // before the parts are emptied
//      each frame:  scenes.update(feed, dt);   // then people(), things(), keeps(), solids() ...
//      F:           scenes.offers() ... scenes.use(id)
//
//  Local axes of a place: x along the pavement, z away from what it stands against (a
//  wall or the kerb), y up. Metres, seconds, hours 0..24. Day 0 is a Monday.
//
//  relief: y is height over the ground right there, not over the middle of the place, so a
//  direction knows nothing of hills: a queue goes up one and every cart in it stands on
//  its own bit. What is higher than kHung, or behind the wall's face, goes with the house. SceneSite::p
//  and local turn that into the world and back; everything in SceneFeed and in the lists
//  given out is where it is in the world. Bodies and carts stay upright.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "CityEvents.h"
#include "FolkGait.h"
#include "../world/LandHeight.h"
#include "../world/NyScenesThings.h"

namespace pm {

enum class SceneKind : uint8_t {
    // StreetScenesFood.cpp
    HotDogs = 0, Halal, Coffee, Chestnuts, Ices, Fruit, Tamales, Soup, Bakery,
    // StreetScenesTrade.cpp
    Shine, News, Books, Flowers, Sunglasses, Scarves, Umbrellas, Moon, Firs, Palms,
    // StreetScenesWorks.cpp
    RoadDrill, Cradle, ShopWindow, Warden, Posters, SignLadder, Sweeping, ShutterUp, ShutterDown, Rubbish, Hosing, Painter,
    // StreetScenesMoves.cpp
    Movers, Parcels, Puncture, Oranges, HatChase, Papers, School, Joggers, Skaters, FirCarriers, Doorman,
    // StreetScenesShow.cpp
    Portrait, Breakers, Statue, Magician, Bubbles, Reporter, Couple, Juggler, Carols,
    // StreetScenesGames.cpp
    Chess, CardTrick, Dominoes, DoubleDutch, Hopscotch, WallBall, Chairs,
    // StreetScenesTalk.cpp
    Tourists, Preacher, Petition, Quarrel, Smokers, OldFriends, LostKeys, Proposal, BellRinger, ClubQueue, NightSingers,
    AwningHuddle, BlownUmbrella, HydrantOpen, PuddleJump,
    Count
};
constexpr int kSceneKinds = (int)SceneKind::Count;

// What a scene stands against, as bits.
enum SceneAnchor : int { SceneWall = 1, SceneKerb = 2, SceneDoor = 4 };
enum class SceneSky : uint8_t { Any = 0, Dry, Rain };
struct SceneInfo {
    const char* name;
    int   anchor;
    float len, deep;                 // the ground it needs, without the way past
    float from, to;                  // hours; from > to: over midnight
    float weight;                    // of all that could be here
    // How much each sort of street wants it, 0..9: offices, old tenements, brownstones, works, the second borough.
    uint8_t taste[5];
    SceneSky sky;
    uint8_t days;                    // bit 0 Monday .. 6 Sunday
    int16_t yearFrom, yearTo;        // days of the year, from > to: over New Year
    uint8_t cast;                    // at the most
    const char* what;                // one line, for a map or a test
};
const SceneInfo& sceneInfo(SceneKind k);

struct SceneSite {
    Vec3  at;                        // on the wall or kerb line, in the middle; the world's height
    float yaw = 0.0f;                // local z
    int   anchor = SceneWall;
    float half = 0.0f, deep = 0.0f;  // the free ground
    float lane = 0.0f;               // z of the middle of the way past
    float left = 0.0f, right = 0.0f; // how far that way runs, along -x and +x
    float wall = 0.0f;               // kerb: z of the houses. Wall: z of the kerb
    float high = 0.0f;               // of the wall behind; for a kerb, what is free overhead
    uint8_t taste = 0;               // which of SceneInfo::taste
    float busy = 1.0f;
    uint32_t seed = 1;
    bool  hill = false;              // raised ground here, or on the way past
    float house = 0.0f;              // a wall's own level, over the pavement in the middle
    static constexpr float kHung = 2.6f;
    Vec3 fwd() const { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
    Vec3 right_() const { return Vec3(std::cos(yaw), 0, -std::sin(yaw)); }
    // How much higher than in the middle that stands which has a place y over (wx, wz), z from the line.
    float rise(float wx, float wz, float y, float z) const {
        if (!hill) return 0.0f;
        return y > kHung || (z < -0.05f && anchor != SceneKerb) ? house : Land::streetAt(wx, wz) - at.y;
    }
    Vec3 p(float x, float y, float z) const {
        Vec3 o = at + right_() * x + fwd() * z + Vec3(0, y, 0);
        if (hill) o.y += rise(o.x, o.z, y, z);
        return o;
    }
    Vec3 local(const Vec3& w) const {
        const Vec3 d = w - at;
        Vec3 o(dot(d, right_()), d.y, dot(d, fwd()));
        if (hill) {                                                   // a person up the street is not up the wall: over his own ground first
            const float land = rise(w.x, w.z, 0.0f, o.z);
            o.y -= d.y - land > kHung ? house : land;
        }
        return o;
    }
};

// What they do beyond FolkAct (StreetScenesPose*.cpp).
enum class ScenePose : uint8_t {
    Act = 0,                         // whatever `act` says
    // ---- arms over any legs: standing, walking ----
    CarryBox, CarryEnd, ShoulderPole, Push, PullCase, Shelter, UmbrellaUp, HoldHands, Offering, HugBag, Hail, Board, Point,
    WaveHand, ArmInArm, HoldMic, Flag, Bell, Sing, MapOpen,
    // ---- on the spot, on their feet (StreetScenesPoseSpot.cpp) ----
    Eat, EatBox, Serve, Grill, Pick, Ladle, Drill, Shovel, Squeegee, PoleSqueegee, OnLadder, HoldLadder, Paste, Paint, Hosing, Ticket,
    HookShutter, Stamp, Browse, TryGlasses, LookUp, WarmHands, Smoke, Knock, Sign,
    // ---- for each other and for a crowd (StreetScenesPoseShow.cpp) ----
    Quarrel, Sulk, Hug, Handshake, ArmRound, Preach, FilmCamera, BoomPole, HoldLight, Bride, Juggle, Statue, Bubble, Trick, TurnRope, Skip, Hop,
    TopRock, Cheer, Throw, HatOn, Startle, Laugh,
    // ---- low ----
    Reach, Mend, Fish, KneelRing, PhotoLow, Windmill, Freeze, HeadSpin, Duck, Cower,
    // ---- sitting; `fit` says on what ----
    ShineShoes, Draw, ChessThink, ChessMove, Slam, PalmRead,
    Skate,
    Count
};
constexpr int kScenePoses = (int)ScenePose::Count;

// Somebody in a scene. Orders are given in the place's axes every frame; the rest is theirs.
struct SceneActor {
    // ---- who ----
    uint32_t seed = 1;
    float    scale = 1.0f;
    bool     here = false;
    // ---- orders ----
    Vec3      to;                    // y: on something the scene brought
    float     face = 0.0f, hurry = 1.25f;
    ScenePose pose = ScenePose::Act;
    FolkAct   act = FolkAct::Stand;
    FolkCarry carry = FolkCarry::Free;
    SceneThing prop = SceneThing::Count;
    float     level = 0.0f;          // how far a stroke, a jump has got: each pose says
    Vec3      aim;                   // the place's axes: what is reached for, pointed or looked at
    FolkFit   fit;
    uint32_t  pair = 0;              // two who talk share it
    int       role = 0;
    bool      strafe = false;        // goes sideways and backwards, facing `face`
    bool      stuck_ = false;        // on a board, a cradle: is where the order says, without steps
    bool      aboard = false;        // and has got on to it
    // ---- body ----
    Vec3     pos;                    // the world
    float    yaw = 0.0f, speed = 0.0f, settle = 1.0f;      // settle: 0 on the way .. 1 in the pose
    Vec3     vel;
    FolkFeet feet;
    bool     off = false;                  // which are not under them any more: carried, or ran
    float    runs = 0.0f, stride = 0.0f;   // 0 walks .. 1 runs; how far through the running stride
    // ---- a story of their own, for whoever directs ----
    int      step = 0, spot = 0;
    float    clock = 0.0f, value = 0.0f;
    // ---- nerves ----
    float    startle = 0.0f, stuckFor = 0.0f;
    Vec3     dodge;                  // the world: aside from somebody who runs
    Vec3  aside;                       // where he jumps to while a runner comes: his place in the queue may move meanwhile
    ScenePose posed = ScenePose::Act;      // the last pose settled into, to blend out of
    bool     arrived() const { return settle > 0.5f; }
};

struct SceneHeld { SceneThing what; Mat4 at; };      // in body space, metres
// The body of an actor now; `aim` is turned into their axes by the site.
void scenePose(const SceneActor& a, const SceneSite& s, double seconds, FolkPose& out, std::vector<SceneHeld>& held);
bool scenePoseMoves(ScenePose p);                    // one of the first group: arms over walking legs
bool scenePoseLow(ScenePose p);
void sceneRun(SceneActor& a, float metres);      // that much further at a run
// For tests: the part of the sole that is on the ground, if any.
bool sceneFoot(const SceneActor& a, int side, Vec3& at);

struct SceneGive { int cash = 0, health = 0; char say[96] = ""; };                  // what the player gets, or pays
struct SceneOffer { char text[72]; Vec3 pos; float radius = 1.5f; int id = 0; int cash = 0; };      // cash < 0: he has to have it
struct SceneWord { Vec3 pos; char text[72]; float since = 0.0f; uint32_t id = 0; };  // somebody says it, over their head
struct SceneKeep { Vec3 at; float radius; };                                          // as Folk::Keep

struct SceneFeed {
    double seconds = 0.0;            // the movers' clock
    int    day = 0;                  // since the first of January, a Monday
    float  hour = 12.0f, rain = 0.0f;
    Vec3   wind;
    Vec3   eye, fwd = Vec3(0, 0, 1);
    float  cosView = 0.50f;          // the cosine of half the picture's diagonal, or less
    Vec3   player, playerVel;
    bool   afoot = true;
    Vec3   danger;                   // a shot, a crash
    float  alarm = 0.0f;             // how strong it is this frame, 0..1
    std::vector<SceneKeep> taken;    // where something bigger is on: a fair, a fire
};

// One place come to life.
struct SceneShow {
    int       site = -1;
    SceneKind kind = SceneKind::HotDogs;
    uint32_t  seed = 1;
    float     t = 0.0f;              // seconds it has been played
    float     over = 0.0f;           // seconds since it ended; 0: it goes on
    float     panic = 0.0f;          // seconds since the shot; 0: none
    std::vector<SceneActor> cast, gone;      // gone: on their way down the pavement
    int       step = 0;              // the scene's own story
    float     clock = 0.0f, value[4] = {};
    float     used[4] = { 1e6f, 1e6f, 1e6f, 1e6f };      // seconds since the player took each offer
    struct Box { float x, z, hx, hz, high; };
    std::vector<Box> boxes;          // what it stands on, the place's axes; of the last frame
};

struct SceneStage;

class StreetScenes {
public:
    // The places. `detail` for the clutter that has no solid.
    void init(const NewYork& city, const RoadNet& net, const NyDetail* detail, uint32_t seed = 0x5CE4Eu);
    const std::vector<SceneSite>& sites() const { return m_sites; }

    void update(const SceneFeed& f, float dt);
    // The player came here all of a sudden: scenes may be where he looks.
    void refill() { m_fresh = true; }

    // ---- this frame ----
    const std::vector<std::unique_ptr<SceneShow>>& shows() const { return m_shows; }
    const std::vector<ScenePiece>& things() const { return m_things; }
    const std::vector<EventSolid>& solids() const { return m_solids; }
    const std::vector<EventPuff>&  puffs() const { return m_puffs; }
    const std::vector<EventLight>& lights() const { return m_lights; }
    const std::vector<EventNoise>& noise() const { return m_noise; }
    const std::vector<SceneWord>&  words() const { return m_words; }
    // For whoever moves the walkers: nobody else stands or goes here.
    const std::vector<SceneKeep>&  keeps() const { return m_keeps; }
    const std::vector<SceneOffer>& offers() const { return m_offers; }
    // The nearest offer to somebody at p; nullptr for none.
    const SceneOffer* offerAt(const Vec3& p) const;
    // Takes one up. The caller has seen to it that the player can pay.
    SceneGive use(int id);

    int   people() const;
    float reach = 72.0f;             // places further than this sleep
    float farOff = 46.0f;            // from here on nobody notices who comes and goes
    int   most = 18;                 // shows at once

    // What would be on here now: the kinds in order, best first. Empty: nothing.
    std::vector<SceneKind> billFor(const SceneSite& s, int day, float hour, float rain) const;
    // For a test, a picture: this scene at this place, played for `warm` seconds.
    SceneShow* force(int site, SceneKind k, const SceneFeed& f, float warm = 30.0f);
    void clear() { m_shows.clear(); m_rest.clear(); }
    static bool fits(const SceneSite& s, SceneKind k);

private:
    friend struct SceneStage;
    void think(const SceneFeed& f);
    void play(SceneShow& w, const SceneFeed& f, float dt, bool warming);
    void move(SceneShow& w, const SceneSite& s, SceneActor& a, const SceneFeed& f, float dt, bool warming);
    void flee(SceneShow& w, const SceneSite& s, const SceneFeed& f);
    bool looked(const SceneFeed& f, const Vec3& p) const;
    std::unique_ptr<SceneShow> open(int site, SceneKind k, const SceneFeed& f, float warm);

    std::vector<SceneSite> m_sites;
    std::vector<std::vector<int>> m_cells;           // sites by 64 m squares, hashed
    std::vector<std::unique_ptr<SceneShow>> m_shows;
    struct Rest { int site; double until; };         // after a shot, a scene that has played out
    std::vector<Rest> m_rest;
    std::vector<ScenePiece> m_things;
    std::vector<EventSolid> m_solids;
    std::vector<EventPuff>  m_puffs;
    std::vector<EventLight> m_lights;
    std::vector<EventNoise> m_noise;
    std::vector<SceneWord>  m_words;
    std::vector<SceneKeep>  m_keeps;
    std::vector<SceneOffer> m_offers;
    struct Give { int id; SceneGive give; };
    std::vector<Give> m_gives;
    float    m_think = 0.0f;
    bool     m_fresh = true;
    Vec3     m_eyeWas;
    float    m_hourWas = -1.0f;
    uint32_t m_seed = 1;
};

} // namespace pm
