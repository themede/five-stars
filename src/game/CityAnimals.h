// =============================================================================
//  CityAnimals.h - pigeons on the squares, gulls on the piers, a cat on a wall.
//
//  Every place an animal can be is found once, when the town is built: a square with
//  room above it for a flock to turn in, a ledge a cat can lie on, a stretch of
//  pavement for a dog on a lead, a wall with a hole at its foot. Near the camera the
//  places come to life; behind it they are given up. The town holds some hundreds of
//  places and a dozen are awake.
//
//  Animals think thirty times a second whatever the picture does, and what is shown
//  is in between two thoughts, so 15 frames a second and 240 show the same pigeon in
//  the same spot. Feet stand where they were put until they are lifted.
//
//  relief: they live on the flat plan of the town - sites(), awake(), trees(), ground(),
//  Animal::now. The feed and alarm() come from the world and are put down on it, and what
//  is given out (shown(), show(), people(), noise(), bodies()) has gone up again: each
//  Animal carries by how much, `land`, so that a ledge and a roost go with their house
//  and nobody drops a metre between a wall and the pavement.
//
//  Nothing here is ever hurt. A bird is always faster than a car, the hawk always
//  misses.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "CityEvents.h"
#include "../world/NyAnimals.h"

namespace pm {

struct AnimalThreat { Vec3 pos, vel; float radius = 0.35f; bool car = false; };        // whoever and whatever goes about

struct AnimalFeed {
    double seconds = 0.0;                // the movers' clock
    float  hour = 12.0f, rain = 0.0f;    // 0..1
    Vec3   eye, player, playerVel;
    bool   afoot = true, press = false;  // F, this frame
    const AnimalThreat* about = nullptr; // people and cars near by, without the player
    int    count = 0;
};

enum class AnimalPlace : uint8_t { Flock = 0, Ledge, Walk, Stray, Rats, Trees, Tower, Count };

struct AnimalSite {
    AnimalPlace place = AnimalPlace::Flock;
    AnimalKind  kind = AnimalKind::Pigeon;
    Vec3  at;
    float yaw = 0.0f, radius = 4.0f, half = 0.0f;      // half: of a walk, along yaw
    int   count = 1;
    bool  wet = false;                   // they swim here
    uint32_t seed = 1;
    std::vector<Vec3> spots;             // to stand on: slots, ledges, foraging places, mouths of holes
    std::vector<Vec3> dirs;              // of each hole: out of the wall. Of each ledge: along it, half its length long
    std::vector<Vec3> roosts;            // up on edges, out of everybody's reach
    std::vector<int>  trees;             // indices into trees()
    Vec3  air;                           // the middle of the room to turn in
    float turn = 0.0f;                   // ... and its radius; 0: none
};

enum class AnimalMood : uint8_t {
    Still = 0, Feed, Go, Rest,           // on their feet; Rest: sitting, lying
    Up, Wheel, Down, Roost,              // birds
    Leap, Climb, Cling, Descend,         // cats and squirrels
    Hide, Creep, Flee, Beg, Count        // Creep: in or out of a hole; Beg: with the player
};

// All that is shown of one, at one thought.
struct CityAnimalLook {
    Vec3  pos, ahead = Vec3(0, 0, 1), up = Vec3(0, 1, 0);        // pos: under the middle, on what it stands on
    Vec3  foot[4];
    float fore = 1, hind = 1;            // how high shoulders and hips are, of standing
    float pitch = 0, roll = 0;           // over that
    float headYaw = 0, headPitch = 0, headOut = 0, tailYaw = 0, tailPitch = 0;
    float spread = 0, wing = 0, tip = 0, sweep = 0;
    bool  legs = true;
};

struct Animal {
    AnimalKind kind = AnimalKind::Pigeon;
    int   look = 0;
    float scale = 1.0f;
    uint32_t rng = 1;
    AnimalMood mood = AnimalMood::Still;
    float t = 0.0f, until = 1.0f;        // in this mood, s
    CityAnimalLook now, was;
    Vec3  vel, goal;
    float speed = 0.0f;                  // on its feet
    Vec3  from, to;                      // a leap, a foot's lift
    Vec3  lift[4];
    float step[4] = { 1, 1, 1, 1 };      // 1: on the ground. Less: on the way
    float took[4] = { .1f, .1f, .1f, .1f };
    float beat = 0.0f, drive = 1.0f;     // wings: phase, and how hard
    float delay = 0.0f;                  // before it is off with the others
    int   slot = 0, tree = -1, tick = 0;
    float high = 0.0f, round = 0.0f;     // on a trunk: height, angle
    float wag = 0.0f, trust = 0.0f;
    Vec3  dodge;                         // away from a wall in the way of its flight
    Vec3  notice;                        // what it looks at
    float pecks = 0.0f;
    bool  shown = true, stuck = false;
    float land = 0.0f, landWas = 0.0f;   // relief: of the ground or the house under it, at the last two thoughts
    bool  slope = false;                 // it stands on the open ground: each foot at its own height
};

struct AnimalGroup {
    int   site = -1;
    std::vector<Animal> all;
    AnimalMood mood = AnimalMood::Feed;  // of a flock as a whole
    float t = 0.0f, until = 10.0f, calm = 10.0f;
    float turn = 1.0f;                   // which way round
    Vec3  scare;
    Vec3  crumbs;                        // where, and how long they last
    float food = 0.0f;
    // who holds the lead
    float s = 0.0f, pause = 0.0f, settle = 0.0f;
    bool  waits = false;
    Vec3  owner;
    float ownerYaw = 0.0f, ownerWas[3] = { 0, 0, 0 };
};

class CityAnimals {
public:
    void init(const NewYork& city, const RoadNet& net, const StandTops& tops, const NyDetail* detail, uint32_t seed = 0xA417u);
    void update(const AnimalFeed& f, float dt);
    // A shot, a crash, a horn: whoever is within `radius` is off.
    void alarm(const Vec3& pos, float radius);

    // For the renderer: fills the mover. `seconds` for the hand that holds a lead.
    void show(NyAnimals& out, const Vec3& eye) const;
    const std::vector<EventPerson>& people() const { return m_people; }          // those with dogs; drawn as the events' people are
    const std::vector<EventNoise>&  noise() const { return m_noise; }
    // Dogs and cats on the ground: for cars and passers-by to mind.
    void bodies(std::vector<EventSpot>& out) const;

    bool offer(char* out, int n) const;                                        // "F  pet the dog"
    bool notice(char* out, int n);
    int  takeReward() { const int r = m_reward; m_reward = 0; return r; }
    int  petted() const { return m_petted; }
    int  fed() const { return m_fed; }
    std::string save() const;
    bool load(const std::string& text);

    const std::vector<AnimalSite>& sites() const { return m_sites; }
    const std::vector<NyTree>& trees() const { return m_trees; }
    const std::vector<std::unique_ptr<AnimalGroup>>& awake() const { return m_awake; }
    const EventGround& ground() const { return m_ground; }
    // The middle of a trunk at a height, as it is drawn.
    Vec3 trunkAt(int tree, float y, float& radius) const;
    // What is shown now of an animal, between its last two thoughts.
    CityAnimalLook shown(const Animal& a) const;
    // Give up every place, as when the player has come here from far off.
    void forget() { m_awake.clear(); }

    int most = 14;                       // places awake at once
    static constexpr float kThink = 1.0f / 30.0f;

private:
    struct Near { Vec3 pos, vel; float radius; bool car, player; };

    // CityAnimalsSurvey.cpp
    void survey(const NyDetail* detail, uint32_t seed);
    bool airOver(AnimalSite& s) const;
    void roostsBy(AnimalSite& s) const;
    void flocks(uint32_t seed);
    void ledges(uint32_t seed, const NyDetail* detail);
    void walks(uint32_t seed);
    void holes(uint32_t seed);
    void groves(uint32_t seed);
    void tower();

    // CityAnimals.cpp
    void wake(const AnimalFeed& f);
    std::unique_ptr<AnimalGroup> begin(int site) const;
    void think(const AnimalFeed& f);
    void interact(const AnimalFeed& f);
    void say(const char* text) { m_say.push_back(text); }
    void sound(CityVoiceKind k, int variant, const Vec3& p, float gain, float lasts);
    // relief: sets `land` by where it is and what it is about; dt 0: at once.
    void ground(const AnimalSite& s, Animal& a, float dt) const;

    // CityAnimalsBody.cpp
    bool solid(const Vec3& p) const { return m_ground.blocked(p); }
    bool walk(Animal& a, const Vec3& goal, float speed, float dt, bool wet = false);
    void feet(Animal& a, float dt) const;
    void place(Animal& a, const Vec3& p, float yaw) const;                     // at once, all feet under it
    void hold(Animal& a, float fore, float hind, float dt, float rate = 6.0f) const;
    void head(Animal& a, const Vec3* at, float pitch, float dt, float rate = 9.0f) const;
    Vec3 sole(const Animal& a, int leg, const Vec3& pos) const;
    static float rnd(Animal& a) { return nykitRnd(a.rng); }
    static float nykitRnd(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.0f / 16777216.0f); }
    static void  to(Animal& a, AnimalMood m, float until) { a.mood = m; a.t = 0; a.until = until; }

    // CityAnimalsBirds.cpp
    void flock(AnimalGroup& g, const AnimalSite& s, const AnimalFeed& f, float dt);
    void peck(AnimalGroup& g, const AnimalSite& s, Animal& a, float dt);
    void fly(Animal& a, const Vec3& want, float dt, bool avoid, const Vec3& haven);
    void hawk(AnimalGroup& g, const AnimalSite& s, float dt);
    void takeOff(AnimalGroup& g, const Vec3& from);

    // CityAnimalsBeasts.cpp
    void cat(AnimalGroup& g, const AnimalSite& s, Animal& a, float dt);
    void dog(AnimalGroup& g, const AnimalSite& s, Animal& a, float dt);
    void owner(AnimalGroup& g, const AnimalSite& s, float dt);
    void rat(AnimalGroup& g, const AnimalSite& s, Animal& a, float dt);
    void squirrel(AnimalGroup& g, const AnimalSite& s, Animal& a, float dt);
    // The nearest thing to be wary of within `reach`: how far, and its speed.
    const Near* worry(const Vec3& p, float reach, float& away, float& speed) const;

    EventGround m_ground;
    std::vector<AnimalSite> m_sites;
    std::vector<NyTree> m_trees;
    std::vector<std::unique_ptr<AnimalGroup>> m_awake;
    std::vector<Near> m_near;
    struct Alarm { Vec3 pos; float radius; };
    std::vector<Alarm> m_alarms;
    std::vector<EventPerson> m_people;
    std::vector<EventNoise> m_noise;
    struct Voice { EventNoise n; float left; };
    std::vector<Voice> m_voices;
    std::vector<std::string> m_say;
    double m_left = 0.0;                  // time not thought about yet
    float  m_blend = 1.0f, m_wake = 0.0f;
    double m_seconds = 0.0;
    float  m_hour = 12.0f, m_rain = 0.0f;
    Vec3   m_player, m_playerVel, m_eye;
    bool   m_afoot = true;
    int    m_reward = 0, m_petted = 0, m_fed = 0;
    std::vector<uint32_t> m_friends;     // of whom it is known
    uint32_t m_voice = 1;
    mutable FolkPose m_hand;
    mutable std::vector<EventPiece> m_held;
};

} // namespace pm
