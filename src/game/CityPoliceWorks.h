// =============================================================================
//  CityPoliceWorks.h - everything of the services that moves and thinks. Internal to
//  CityPolice*.cpp and their tests.
//
//  One step is a thirtieth of a second. In it, in this order:
//
//      CityPoliceDesk     acts become calls, calls become what the police know
//      CityPoliceEyes     who sees the player, and is sure of it
//      CityPoliceHunt     what each who is after him does: behind, round, ahead, at the door
//      CityPoliceSearch   where he may have got to since: a cloud of guesses that walk
//      CityPoliceCustody  the hand on the shoulder, the cuffs, the desk, the cell
//      CityPoliceRoad     patrol cars and who gets out of them, road blocks, "pull over"
//      CityPoliceAir      the helicopter
//      CityPoliceTown     what goes on when nobody runs: scenes, begun and ended out of sight
//      CityPoliceFeet     the way there, and the walking of it
//
//  relief: all of them think on the plan, where the ground is y = 0 even on a hill. frame()
//  and CityPolice's calls put what comes in down on it, show() and the lists put what goes
//  out back up; in the game itself are only sight lines and the helicopter.
//
//  A PoliceMan is anybody with a body here: an officer, a medic, a thief, a driver who
//  shouts about his ticket. He is known by his place in `men`; `serial` tells whether it
//  is still the same one.
// =============================================================================
#pragma once
#include <deque>
#include <memory>
#include <string>
#include <vector>
#include "CityPolice.h"
#include "CityPoliceGround.h"
#include "CityPoliceWords.h"
#include "FolkBody.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"

namespace pm {

enum class PoliceRole : uint8_t { Beat = 0, Post, Rider, Warden, TowHand, Patrol, Guard, Sergeant, Medic, Fireman, Civilian, Count };
inline bool policeOfficer(PoliceRole r) { return r <= PoliceRole::Rider || r == PoliceRole::Patrol || r == PoliceRole::Guard; }

// What one who is after the player is at.
enum class PolicePart : uint8_t {
    None = 0,
    Word,                        // walks up to him and talks
    Chase, Second,               // behind him; and behind the first, a little to the side
    Flank,                       // round the other way, to come out beside him
    Ahead,                       // to where he will be, and waits there
    Exit,                        // at a door or the head of a stair he must come out of
    Hold,                        // he is armed: not nearer, calling to him
    Comb,                        // looks where he may be
    Escort                       // has him by the arm
};

struct PoliceMan {
    bool  here = false;
    int   id = 0;
    uint32_t serial = 0, seed = 1;
    PoliceRole role = PoliceRole::Beat;
    PoliceTemper temper = PoliceTemper::Kind;
    PoliceWear wear = PoliceWear::Plain;
    std::string name;                                     // "Officer Reyes"; of others "The driver"
    std::string unit;                                     // on the radio: "Four David"

    // ---- the body ----
    Vec3  pos, was;
    float yaw = 0, yawWas = 0, travel = 0, travelWas = 0, speed = 0, scale = 1, settle = 1;
    float tall = 1.0f;
    PoliceDo   does = PoliceDo::Nothing;
    EventPose  pose = EventPose::Folk;
    FolkAct    act = FolkAct::Stand;
    FolkCarry  carry = FolkCarry::Free;
    PoliceThing held = PoliceThing::Count;
    FolkFit    fit;
    float level = 0.0f;
    Vec3  aim;                                            // in the world: what is pointed at, lit, worked on
    bool  aims = false, vest = false, woman = false, aboard = false;      // aboard: in a car, not to be seen
    uint8_t outfit = 0, skin = 0;
    float doesFor = -1.0f;                                // seconds left of a gesture; <0: until told
    float health = 100.0f, down = 0.0f, flinch = 0.0f;    // down: seconds he will still lie there
    bool  mounted = false;
    uint8_t horse = 0;

    // ---- the way ----
    Vec3  goal;
    float want = 0.0f, near_ = 0.5f;                      // m/s wanted; how near is there
    bool  going = false, lost = false, straight = false;  // lost: there is no way
    bool  planned = false;                                // `way` is a whole answer, not a first guess
    std::vector<Vec3> way;
    size_t leg = 0;
    std::unique_ptr<PoliceWay> search;
    std::vector<Vec3> route;                              // the long way still to be done after this one
    float stuck = 0.0f, asked = 0.0f;                     // seconds without getting anywhere; since the way was asked for
    int   crossing = -1;                                  // at whose kerb he waits
    int   face = -9;                                      // a man, kYou, or none
    float turnTo = 0.0f;                                  // yaw wanted when he stands
    float side = 0.0f;                                    // metres he keeps to the right of his way
    float breath = 1.0f;

    // ---- the eyes ----
    bool  seeing = false, knows = false;                  // the player is in his sight; and he is sure it is him
    float notice = 0.0f, lookIn = 0.0f, lookYaw = 0.0f;   // 0..1; until he looks again; where the head is turned
    float sawFor = 0.0f, blindFor = 99.0f;

    // ---- what he is there for ----
    int   scene = -1;                                     // the number of the scene he plays in
    int   mate = -1;
    int   car = -1;                                       // the unit he came in, and goes back to
    PolicePart part = PolicePart::None;
    Vec3  post;                                           // of his part
    float clock = 0.0f, sayIn = 0.0f, reach = 0.0f;
    float paused = 0.0f;                                  // stands and talks with the player so long, then goes on
    bool  leaving = false;

    static constexpr int kYou = -1;
    Vec3 eye() const { return pos + Vec3(0, mounted ? 2.35f : 1.62f * scale, 0); }
    Vec3 fwd() const { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
    bool up() const { return here && !aboard && down <= 0.0f && health > 0.0f; }
};

// ---- what they know, and how they came to -------------------------------------------------
struct PoliceReport { PoliceAct act = PoliceAct::Nuisance; float severity = 1.0f; Vec3 where, heading; PoliceLook look; bool seen = false; float in = 0.0f; int callers = 1; };
struct PoliceCaller { Vec3 pos; PoliceReport what; float clock = 0.0f, dial = 4.0f, talk = 7.0f; int said = 0; bool over = false; uint32_t seed = 1; };
struct PoliceAir { std::string who, text; float wait = 0.0f, left = 0.0f; Vec3 from; };

// Where he may be: a guess walks the pavements as a man would who does not want to be seen.
struct PoliceGuess { Vec3 pos; int edge = -1; float t = 0.0f, dir = 1.0f, pace = 2.0f, weight = 1.0f, wait = 0.0f; bool hidden = false; };

struct PoliceBlock {                                       // across a road
    bool  on = false;
    int   link = -1;
    Vec3  at, fwd;                                         // fwd: the way he comes from
    float half = 5.0f, age = 0.0f, gone = 0.0f;
    std::vector<int> men;
};

// ---- a small thing that happens, played by a few --------------------------------------------------
class PoliceScene;
struct PoliceSceneInfo {
    const char* key;
    float hour0, hour1;                                    // may go over midnight
    float weight;                                          // how often, against the others
    int   most;                                            // of this kind at once
    bool  dry, crime;                                      // not in the rain; not while they are after the player
    std::unique_ptr<PoliceScene> (*make)();
};
const std::vector<PoliceSceneInfo>& policeScenes();
int policeSceneKind(const char* key);

struct PolicePlace {                                       // somewhere on a pavement
    Vec3 at, along = Vec3(0, 0, 1), in = Vec3(1, 0, 0);    // along the street, to the houses
    float yaw() const { return std::atan2(along.x, along.z); }
    float yawIn() const { return std::atan2(in.x, in.z); }
    Vec3 p(float a, float i) const { return at + along * a + in * i; }
};
struct PolicePost { Vec3 at; float yaw = 0.0f; int two = 1; const char* name = ""; };        // where somebody always stands
struct ParkedAt { Vec3 at, fwd; float half = 2.2f; int place = -1; bool here = true; };     // place: CurbCars'; here: it stands there now

struct PoliceWorks {
    // ---- the town, once (CityPoliceTown.cpp) ----
    PoliceGround ground;
    PoliceWords  words;
    WalkNet*     walk = nullptr;
    const RoadNet* roads = nullptr;
    const PoliceTuning* tuning = nullptr;
    const std::function<bool(int, PoliceAct, PoliceLook&, Vec3&)>* testify = nullptr;
    std::vector<PolicePost> posts;
    std::vector<ParkedAt> parked;
    std::vector<Vec3> hydrants, doorways, corners, ride;   // ride: the way round the park, on a horse
    Vec3  desk, clerk, cell, street;                       // in the precinct; street: before its door
    float deskYaw = 0.0f, streetYaw = 0.0f;
    uint32_t rng = 1;
    void survey(const NyDetail* detail);

    // ---- now ----
    PoliceFeed feed;                                       // on the plan, all of it
    Vec3  eyeAt;                                           // the camera where it is
    std::vector<PolicePasser> people_;
    std::vector<PolicePatrol> cars_;
    std::vector<PoliceTraffic> traffic_;
    double t = 0.0;                                        // seconds of the services' own clock
    float left = 0.0f;                                     // of a frame, not yet stepped
    Vec3  you, youWas, youVel;                             // the player in this step, and how he goes
    Vec3  youLast;                                         // ... at the end of the last frame
    float youYaw = 0.0f, youStill = 0.0f;                  // seconds he has stood
    int   youRoom = -1, youNear = 0;                       // people within four metres of him
    std::vector<Vec3> trail;                               // where he has walked: a way that can be gone
    bool  press = false, held = false;                     // F, kept for the next step
    int   choice = -1;
    long  steps = 0;
    void frame(const PoliceFeed& f, float dt);
    void step();
    void where();

    float rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) * (1.0f / 16777216.0f); }
    float rnd(float a, float b) { return a + (b - a) * rnd(); }
    int   dice(int n) { return n < 1 ? 0 : std::min((int)(rnd() * (float)n), n - 1); }
    bool  night() const { return feed.hour < 6.3f || feed.hour > 19.3f; }

    // ---- people (CityPoliceFeet.cpp) ----
    std::deque<PoliceMan> men;                             // a deque: a reference lives through an enlistment
    uint32_t serial = 0;
    int   enlist(PoliceRole role, const Vec3& at, float yaw, uint32_t seed = 0);
    void  dismiss(int id);
    PoliceMan& man(int id) { return men[(size_t)id]; }
    const PoliceMan& man(int id) const { return men[(size_t)id]; }
    bool  valid(int id) const { return id >= 0 && id < (int)men.size() && men[(size_t)id].here; }
    bool  looked(const Vec3& p) const;                     // in the picture, or so near that he would turn round
    bool  mayCome(const Vec3& p) const;                    // somebody may be there who was not
    void  go(int id, const Vec3& to, float pace, float near_ = 0.5f);
    void  halt(int id);
    bool  arrived(int id) const { return !men[(size_t)id].going; }
    void  gesture(int id, PoliceDo d, float seconds = -1.0f) { PoliceMan& m = men[(size_t)id]; m.does = d; m.doesFor = seconds; }
    void  faceTo(int id, const Vec3& p) { PoliceMan& m = men[(size_t)id]; m.face = -9; m.turnTo = std::atan2(p.x - m.pos.x, p.z - m.pos.z); }
    void  walkAll();
    void  plan(PoliceMan& m);
    void  follow(PoliceMan& m, const Vec3& to, float pace, float near_);        // like go(), for a goal that moves
    void  move(PoliceMan& m);
    bool  mayCross(int crossing) const;
    int   squares = 0;                                     // of the search, left in this step
    int   longWays = 0;
    int   planTurn = 0;

    // ---- words ----
    std::vector<PoliceSpeech> speech;
    std::vector<PoliceRadioLine> radio;
    std::deque<PoliceAir> air;
    float airQuiet = 0.0f, idleIn = 40.0f;
    PoliceSlots slots(const Vec3& at, const Vec3& way) const;
    void  say(int id, PoliceSay on, float chance = 1.0f);
    void  say(int id, const std::string& text);
    void  sayYou(const std::string& text);
    bool  talks(int id) const;                             // his last words are still in the air
    void  onAir(PoliceSay on, int id, const Vec3& at, const Vec3& way, float wait = 0.0f, PoliceAct act = PoliceAct::Count);     // id -1: dispatch
    void  voices(float dt);
    std::vector<std::string> notices;
    void  tell(const std::string& s) { if (notices.size() < 6) notices.push_back(s); }

    // ---- what is known (CityPoliceDesk.cpp) ----
    PoliceStance stance = PoliceStance::Calm;
    PoliceFile file;
    PoliceLook look;                                       // how they would know him
    int   level = 0;                                       // the stars
    std::vector<PoliceCaller> callers;
    std::vector<PoliceReport> reports;                     // on their way to be known
    struct Lately { PoliceAct act; Vec3 where; double t; };
    std::vector<Lately> lately;
    std::string lastCall;
    void  act(PoliceAct a, const Vec3& where, float severity);
    void  witness(PoliceAct a, const Vec3& where, float severity);
    PoliceLook lookOf(float away, bool wheels) const;
    void  known(const PoliceReport& r);
    void  deskWork();
    std::vector<PoliceRide> rides;
    std::vector<Vec3> helped;                              // where a medic has seen to somebody of the crowd
    std::vector<std::pair<Vec3, double>> tended;           // ... so that nobody goes there twice
    float rideIn = 0.0f;                                   // until the next car is called to him
    void  callCar(WagonKind k, const Vec3& at) { if (rides.size() < 8) rides.push_back({ k, landUp(at) }); }

    // ---- who sees him (CityPoliceEyes.cpp) ----
    bool  seenNow = false;
    float blind = 99.0f;                                   // seconds since anybody saw him
    Vec3  last, lastVel;                                   // where he was then, and how he went
    void  eyes();
    float sightRange(const PoliceMan& m) const;
    bool  wouldKnow(float away) const;                     // his look is what they were told

    // ---- after him (CityPoliceHunt.cpp) ----
    float hunt = 0.0f, thinkIn = 0.0f, reinforceIn = 0.0f, giveUpIn = 0.0f, coldFor = 0.0f, cry = 0.0f;
    float armedFor = 0.0f, calmFor = 0.0f;
    int   wordMan = -1, wordStage = 0, answer_ = 0;           // answer_: what the player answered
    float wordClock = 0.0f, wordAway = 0.0f;
    PoliceAct wordAct = PoliceAct::Nuisance;
    float grip = 0.0f;                                     // 0..1: how well they have hold of him
    int   gripMan = -1;
    bool  resisted = false;
    float stunIn = 0.0f, stunAim = 0.0f;
    int   stunMan = -1;
    void  begin(int level_, const Vec3& at);
    void  huntStep();
    void  wordStep();
    void  assign();
    void  play(PoliceMan& m);
    void  reinforce();
    void  release(PoliceMan& m);
    void  standDown(bool caught);
    int   hunters() const;
    float runs(const PoliceMan& m) const;                  // m/s he can do just now
    bool  ahead(const PoliceMan& m, Vec3& out) const;      // a corner he reaches before the player does
    std::vector<Vec3> doors_;                              // the ways out of where he is
    float doorsFor = 0.0f;

    // ---- looking (CityPoliceSearch.cpp) ----
    std::vector<PoliceGuess> guess;
    float searchFor = 0.0f, searchLast = 60.0f;            // so long already; so long at most
    std::vector<int> paves;                                // the pavements round the last place
    void  guessBegin();
    void  guessStep();
    bool  guessBest(const PoliceMan& m, Vec3& out);
    void  guessPlace(PoliceGuess& g, const Vec3& at, const Vec3& way);
    float radius() const;

    // ---- they have him (CityPoliceCustody.cpp) ----
    float custody = 0.0f, fade = 0.0f, hoursLeft = 0.0f;
    int   holder = -1, sergeant = -1, guard = -1, deskStage = 0, paidOff = 0;
    bool  friendCalled = false;
    std::vector<std::string> options;
    std::vector<PoliceOrder> orders;
    void  order(PoliceOrder::Kind k, float amount = 0.0f, const Vec3& pos = Vec3(), float yaw = 0.0f, const Vec3& push = Vec3()) { orders.push_back({ k, amount, yaw, k == PoliceOrder::Move || k == PoliceOrder::Stun ? landUp(pos) : pos, push }); }
    void  arrest(int by);
    void  custodyStep();
    void  letGo();
    std::string hello;                                     // the prompt for F, when there is one
    int   helloMan = -1;
    float helloIn = 0.0f;
    void  helloStep();

    // ---- cars and roads (CityPoliceRoad.cpp) ----
    struct CarOut { int unit; float until; };
    std::vector<CarOut> carsOut;                           // whose crews are on foot
    std::vector<PoliceBlock> blocks;
    std::vector<int> shut;
    float blockIn = 0.0f, pullFor = 0.0f, pullStill = 0.0f, pavementFor = 0.0f, driveIn = 0.0f, redIn = 0.0f;
    int   redLink = -1;
    void  roadStep();
    void  driverStep();                                    // what the player does at the wheel before an officer's eyes
    bool  crewOut(const PolicePatrol& c, int most);
    void  crewBack(PoliceMan& m);
    const PolicePatrol* patrol(int unit) const;
    const PolicePatrol* patrolNear(const Vec3& p, float within, WagonKind kind, bool standing = true) const;
    bool  blockAhead();
    void  blockScene(EventScene& s) const;

    // ---- in the air (CityPoliceAir.cpp) ----
    bool  copterUp = false, copterLeaves = false, copterSees = false;
    PoliceCopter copter, copterWas;
    float copterFor = 0.0f, copterSay = 0.0f, copterBlind = 0.0f;
    Vec3  beamAt;
    float copterFloor = 0.0f;
    bool  copterHas = false;
    std::vector<Vec3> crowns;                              // trees thick enough to be under: x, radius, z
    bool  underTree(const Vec3& p) const;
    void  airStep();

    // ---- the town's own day (CityPoliceTown.cpp) ----
    std::vector<std::unique_ptr<PoliceScene>> scenes;
    int   sceneCount = 0;
    float sceneIn = 1.0f;
    std::vector<int> ended;                                // by kind
    std::vector<double> lastOf;                            // by kind: when it last began
    void  townStep();
    bool  start(int kind, const PolicePlace& at, bool forced = false);
    bool  place(const Vec3& around, float least, float most, PolicePlace& out, bool hidden = true);
    PoliceScene* scene(int number);
    void  leaveScene(int id);                              // an officer is wanted elsewhere

    // ---- what is shown ----
    std::vector<PoliceFigure> figures;
    std::vector<PoliceMount> mounts;
    std::vector<PolicePieceAt> loose;                      // their things, put down somewhere
    std::vector<PoliceRoadUser> inRoad;
    EventScene scene_;
    PoliceCopter copterShown;
    void  show(float alpha);
    std::vector<PoliceSpeech> spoken;                      // `speech` over heads that stand on a hill

    void  init(const NewYork& city, const RoadNet& net, const NyDetail* detail, WalkNet& w, uint32_t seed);
    void  forget();
    static constexpr float kDt = 1.0f / 30.0f;
};

inline float policeYaw(const Vec3& a, const Vec3& b) { return std::atan2(b.x - a.x, b.z - a.z); }

} // namespace pm
