// =============================================================================
//  CityPolice.h - the services of the town as people: police, medics, firemen.
//
//  Wanted.h is a number that cools. Here the number is what an officer knows. A crime
//  that nobody saw is no crime; one that somebody saw is a telephone call, and the call
//  takes its time; then the radio says what was seen, a coat of this colour, a car like
//  that, and those who are near go and look. They know where he was last, not where he is.
//
//  Most of the day nobody is after the player. Pairs walk their beats and talk, two ride
//  in the park, a warden writes tickets, a thief is caught by somebody else, a medic kneels
//  by a cyclist, a hydrant is opened and found good.
//
//      PoliceGround   where a body fits and what an eye sees     (CityPoliceGround.h)
//      PoliceLaw      what is forbidden and what it costs        (CityPoliceLaw.h)
//      PoliceWords    what they say, on the street and the air   (CityPoliceWords.h)
//      PoliceWorks    all that moves and thinks; internal        (CityPoliceWorks.h)
//      PoliceFigure   one of them as he is drawn                 (CityPoliceFigure.h)
//      CityPolice     the one object the game holds
//
//  It draws nothing and drives nothing. People come out as PoliceFigure for
//  CityPoliceDraw; barriers, lamps, steam, parked patrol cars as an EventScene for the
//  events' own drawing; a car that is wanted somewhere is a PoliceRide for
//  CityService::call. It thinks thirty times a second whatever the frame.
//
//      police.init(city, roads, tops, &detail, walk);
//      police.act(PoliceAct::Assault, where);                 when the player does something
//      each frame:  police.update(feed, dt);                  then the lists, take(), takeRide()
//
//  Units: metres, seconds, whole dollars, hours 0..24.
// =============================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "CityEvents.h"
#include "CityPoliceFigure.h"
#include "CityPoliceLaw.h"

namespace pm {
class PoliceGround;
class CurbCars;
struct PoliceWorks;

// ---- what it is told, every frame -------------------------------------------------
struct PolicePasser { Vec3 pos; bool hurt = false; int soul = -1; };                         // somebody about: a witness, a shoulder to hide behind, or lying there
struct PolicePatrol {                                                         // a car, van, engine or ambulance of CityService
    WagonKind kind = WagonKind::PoliceCar;
    int   unit = -1;
    Vec3  pos;
    float yaw = 0.0f, speed = 0.0f;
    bool  atScene = false;                                                    // stands where it was called to
};
struct PoliceTraffic { Vec3 pos, vel; float half = 2.3f; };                   // a moving car near by, so that nobody steps in front of it
struct PoliceFeed {
    double seconds = 0.0;                // the movers' clock
    int    day = 0;
    float  hour = 12.0f;
    float  rain = 0.0f, snow = 0.0f, fog = 0.0f;      // 0..1
    Vec3   wind;
    Vec3   eye, look = Vec3(0, 0, 1);    // the camera: nobody comes or goes in the picture
    float  cosView = 0.55f;
    Vec3   player, playerVel;
    float  yaw = 0.0f;
    int    coat = -1;                    // 0..11 as Soldier::drawPedestrian's outfit; -1: what he came in
    bool   driving = false;
    float  carSpeed = 0.0f;              // m/s
    int    carPaint = 0;                 // 0..7: policePaint()
    uint32_t carPlate = 0;               // any number that is this car's alone
    bool   stolen = false;               // the car is not his
    bool   armed = false;                // a gun or a blade in his hand, for all to see
    bool   down = false;                 // lying, dead, asleep
    bool   press = false, held = false;  // F
    int    choice = -1;                  // a number key: 0..3
    bool   away = false;                 // a menu: everything stands still
    bool   busy = false;                 // a mission, a train, a game: nothing small is begun with him
    int    cash = 0;
    const PolicePasser*  people = nullptr;  int peopleCount = 0;
    const PolicePatrol*  cars = nullptr;    int carCount = 0;
    const PoliceTraffic* traffic = nullptr; int trafficCount = 0;
};

// ---- what it wants done ------------------------------------------------------------
struct PoliceOrder {
    enum Kind : int {
        Pay = 0,                         // take `amount` dollars; what is not there stays owed
        Stun,                            // knock him down with `push` (kg m/s): the dart has hit
        Hold,                            // his keys do nothing from now on, he stands and is led
        Free,                            // they work again
        Move,                            // he is at `pos`, looking along `yaw`, out of any car
        Hours,                           // the clock goes on by `amount` hours
        Disarm                           // whatever is in his hands is put away, and kept if amount is 1
    } kind = Pay;
    float amount = 0.0f, yaw = 0.0f;
    Vec3  pos, push;
};
struct PoliceRide { WagonKind kind = WagonKind::PoliceCar; Vec3 at; };        // for CityService::call

// ---- what is seen and read ------------------------------------------------------------
struct PoliceSpeech { std::string who, text; Vec3 pos; float left = 0.0f; bool yours = false; int man = -1; };
struct PoliceRadioLine { std::string who, text; float left = 0.0f, near_ = 0.0f; };          // near_: 1 at the player's ear .. 0 not to be heard
struct PoliceMark { enum Kind : uint8_t { Officer = 0, Chaser, Car, Copter, Block, Medic, Caller } kind; Vec3 pos; float yaw = 0.0f; };
struct PoliceRoadUser { Vec3 pos, vel; float half = 0.35f, wide = 0.3f; Vec3 fwd = Vec3(0, 0, 1); };

enum class PoliceStance : uint8_t {
    Calm = 0,
    Reported,                            // somebody is on the telephone, or the call is being passed on
    Word,                                // an officer wants to speak to him; he is not wanted yet
    Hunt,                                // they see him
    Search,                              // they do not
    Cuffs, Ride, Desk, Cell              // they have him
};

// How hard it is. The numbers are what the tests hold to be fair.
struct PoliceTuning {
    float legs = 1.0f;                   // how fast they run
    float eyes = 1.0f;                   // how far they see
    float patience = 1.0f;               // how long they look for him
    float grip = 1.0f;                   // how soon a hand on the shoulder is an arrest
    float callers = 1.0f;                // how many of those who see something ring up
    int   most = 12;                     // officers after him at once
    bool  town = true;                   // beats, wardens, small crimes; false: only what the player does
    static PoliceTuning easy() { PoliceTuning t; t.legs = .93f; t.eyes = .85f; t.patience = .75f; t.grip = .7f; t.callers = .7f; t.most = 8; return t; }
    static PoliceTuning hard() { PoliceTuning t; t.legs = 1.05f; t.eyes = 1.12f; t.patience = 1.3f; t.grip = 1.3f; t.callers = 1.3f; t.most = 14; return t; }
};

const char* policePaint(int i);          // "white", "dark blue": 8 of them
const char* policeCoat(int outfit);      // "a red jacket": of the twelve outfits, and of -1

class CityPolice {
public:
    CityPolice();
    ~CityPolice();
    // `walk` so that whoever steps on a crossing is seen by the drivers.
    void init(const NewYork& city, const RoadNet& roads, const StandTops& tops, const NyDetail* detail, WalkNet& walk, uint32_t seed = 0xB1E5u);
    PoliceTuning tuning;
    // Somebody of PolicePasser::soul has seen or heard it: does he ring, and what does he say? May be left out.
    std::function<bool(int soul, PoliceAct a, PoliceLook& look, Vec3& where)> testify;
    // Somebody has come to them with it, later.
    void told(PoliceAct a, const PoliceLook& look, const Vec3& where, float severity = 1.0f);

    // ---- what the player does ----------------------------------------------------
    // At a place, by hand or by car. Whether anybody knows of it is found out here.
    void act(PoliceAct a, const Vec3& where, float severity = 1.0f);
    void update(const PoliceFeed& f, float dt);

    // ---- what the world does to them -----------------------------------------------
    // A bullet, a fist: which figure is hit first along the ray; -1: none.
    int  ray(const Vec3& from, const Vec3& dir, float most, float& at) const;
    // One of figures() is hurt. By the player it is also an act; do not report it again.
    void hurt(int man, float damage, const Vec3& push, bool byPlayer);
    // Feet out of whoever stands there: true when moved.
    bool push(Vec3& feet, float radius) const;

    // ---- for the wanted level, the map, the screen -----------------------------------
    PoliceStance stance() const;
    int   stars() const;                 // 0..5: how much they mind
    bool  seen() const;                  // somebody has him in sight now
    float lose() const;                  // 0..1: how near he is to being given up
    Vec3  lastKnown() const;
    float radius() const;                // of the ground they search
    bool  holding() const;               // from the cuffs to the street again
    float fade() const;                  // 1: the picture is black
    float grab() const;                  // 0..1: how well they have got hold of him
    void  marks(std::vector<PoliceMark>& out) const;
    std::string wantedFor() const;       // "assault, a stolen car; a man in a red jacket"
    const std::vector<PoliceCharge>& charges() const;
    int   owed() const;                  // fines not paid

    bool offer(char* out, int n) const;                          // "F  talk to the officer"
    const std::vector<std::string>& choices() const;             // number keys, while not empty
    const std::vector<PoliceSpeech>& lines() const;
    const std::vector<PoliceRadioLine>& radio() const;
    bool notice(char* out, int n);
    bool take(PoliceOrder& out);
    bool takeRide(PoliceRide& out);
    bool takeHelped(Vec3& at);           // a medic is done with somebody of the crowd who lay there: he may get up, or be gone

    // ---- to be drawn, heard, bumped into ----------------------------------------------
    const std::vector<PoliceFigure>& figures() const;
    const EventScene& scene() const;                             // people is empty: they are figures()
    void  addTo(EventScene& all) const;                          // for one CityEventsDraw over both
    const std::vector<PoliceMount>& mounts() const;
    const std::vector<PolicePieceAt>& pieces() const;            // a case put down, a ticket under a wiper
    const PoliceCopter* copter() const;                          // nullptr: none is up
    const std::vector<PoliceRoadUser>& inRoad() const;
    const std::vector<int>& blocked() const;                     // links shut by a road block, sorted

    std::string save() const;
    bool load(const std::string& text);                          // text that is no save changes nothing
    void forget();                                               // a new game, a mission: nobody is after him

    // ---- for a test, a menu, a picture ---------------------------------------------------
    int   sceneKinds() const;
    const char* sceneName(int kind) const;
    bool  begin(int kind, const Vec3& around, float least = 12.0f, float most = 70.0f);
    int   running(int kind = -1) const;                          // how many of a kind are on; -1: of all
    int   finished(int kind) const;                              // ... have come to their own end
    PoliceWorks& works() { return *m; }
    // Each frame, once CurbCars has been updated: which cars wardens, tow crews and patrols find.
    void kerbs(const CurbCars& curb, const Vec3& eye, float dt);
    const PoliceGround& ground() const;
    static constexpr float kStep = 1.0f / 30.0f;

private:
    std::unique_ptr<PoliceWorks> m;
    float m_kerbIn = 0.0f;
};

} // namespace pm
