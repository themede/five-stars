// =============================================================================
//  Folk.h - the people of New York who are only seen.
//
//  The halls, platforms, shops and lawns of the district are full of places where
//  somebody could be (FolkPlan). This decides who is there now: by the hour, the
//  weather and a number for each place, so the same evening is the same evening
//  twice. Only near the eye, never more than `cap`, and nobody comes or goes while
//  they are looked at, unless far away.
//
//  They stand, sit, work and play (FolkPose) and walk their ways on feet that stay
//  put (FolkGait). They go round the player and each other, and have no bodies: no
//  bullet, car or shoulder touches them. A Crowd actor costs a hundred of these.
//
//  relief: everything of FolkFeed, and Person::pos, feet and place, is where it is in the
//  world. Only the ways they follow lie on the flat plan (FolkPlan.h), and the StandTops
//  handed to the surveys are the plan's.
//
//      folk.survey(city, detail, tops);        // before NewYorkRender::create
//      folk.init(rig);                         // the pedestrian meshes' rig
//      movers.push_back(folk.makeProps());     // what they hold, drawn as a NyMover
//      each frame:  folk.update(feed, dt);     // before the movers are placed
//                   folk.draw(...)             // in every pass the crowd is drawn in
// =============================================================================
#pragma once
#include <cmath>
#include <memory>
#include <unordered_map>
#include <vector>
#include "FolkGait.h"
#include "FolkPlan.h"
#include "FolkProps.h"
#define PM_FOLK_FOLLOWS 1

namespace pm {

class RoadNet;
class Soldier;
class Renderer;

struct FolkFeed {
    Vec3   eye, fwd = Vec3(0, 0, 1);
    float  cosView = 0.50f;            // the cosine of half the picture's diagonal, or less
    Vec3   player;                     // his feet
    bool   afoot = true;               // false: at a wheel, in a train; nobody makes way
    float  hour = 12.0f;
    double seconds = 0.0;              // the movers' clock: trains and music go by it
    float  rain = 0.0f;                // 0..1
    float  degrees = 18.0f;            // of the air, for what they put on
};
class Townsfolk;
class MindsStage;
class NewYork;
struct FolkFrustum { Vec3 eye, fwd, right, up; float tanHalf = 0.6f, aspect = 1.78f; };

class Folk {
public:
    MindsStage* stage = nullptr;       // people with an aim of their own (Minds) in place of those who go round
    const Townsfolk* town = nullptr;   // who they are and what they wear; without it, two bodies in many colours
    struct Person {
        uint32_t  key = 0;             // which place, way or seat
        uint32_t  life = 0;            // which of the people who take it in turn
        FolkWho   who;
        int       look = 0;            // the body and its clothes, as StandIn::look
        int       town = -1;           // the same in Townsfolk, which goes before it
        int       hall = -1;           // -1: in a train
        FolkJob   job = FolkJob::Stand;
        FolkAct   act = FolkAct::Stand;
        FolkFit   fit;
        Vec3      pos;                 // the floor under them
        float     yaw = 0.0f;
        float     away = 0.0f;         // metres from the eye
        bool      wanted = true, seen = false;
        FolkPose  pose;
        Mat4      place;
        std::vector<Mat4> bones;
        // on their way
        bool      walks = false;
        int       path = -1;
        FolkCarry carry = FolkCarry::Free;
        FolkFeet  feet;
        float     lane = 0.0f;         // on a pavement: 0 at its left edge .. 1 at the right
        float     s = 0.0f, side = 0.0f, dir = 1.0f, speed = 0.0f, pace = 1.1f, wait = 0.0f, stuck = 0.0f;
        bool      barred = false;
        // in a train
        bool      rides = false;
        bool      el = false;
        int       train = 0, car = 0;
        Vec3      in;                  // from the middle of the car's floor
    };
    int   cap = 80;                    // at once, 60 to 90
    // Places that are somebody else's, for now or for good: a chess table with a game on it.
    struct Keep { Vec3 at; float radius; };
    std::vector<Keep> closed;
    float reach = 72.0f;               // nobody is further
    float farOff = 46.0f;              // somebody who appears this far off is not noticed

    void survey(const NewYork& city, const NyDetail& detail, const StandTops& tops, uint32_t seed = 0xF01Cu);
    // The pavements instead, with a crowd of their own. They wait for the lights and
    // tell the drivers when they are on a crossing.
    void surveyStreets(const NewYork& city, const StandTops& tops, WalkNet& walk, const RoadNet& roads, uint32_t seed = 0x57EEu);
    void init(const HumanRig& mesh);
    std::unique_ptr<NyMover> makeProps();      // call once; keep it as long as the folk

    void update(const FolkFeed& f, float dt);
    void draw(Renderer& gfx, const Soldier* people, const FolkFrustum& view, bool shadowPass, bool shadowMap) const;
    // As if the player had just come here: everybody may appear at once.
    void refill() { m_fresh = true; }

    const FolkPlan& plan() const { return m_plan; }
    const std::vector<std::unique_ptr<Person>>& people() const { return m_people; }
    int  count() const { return (int)m_people.size(); }

private:
    const NewYork* m_city = nullptr;
    FolkFeed m_now;
    void clothe(Person& p, uint32_t seed, bool outdoors, FolkHall hall) const;
    struct Want { float score; uint32_t key, life; Vec3 pos; };
    struct Floor : FolkFeet::Floor {
        const StandTops* tops = nullptr;
        float flat = 0.0f;
        bool  level = true;
        bool  hill = false;            // relief: `flat` and `tops` are the plan's, the answer is not
        float under(float x, float z, float near_) const override;
    };
    struct Seat { Vec3 in; float yaw; int kind; };          // kind 0 a seat, 1 a rail, 2 a pole

    void think(const FolkFeed& f);
    void follow(const FolkFeed& f, float dt);          // MindsFolk.cpp
    void gatherRoom(int room, const FolkFeed& f, float extra);
    void gatherTrains(const FolkFeed& f);
public:
    bool noSubway = false;             // under: down there UnderRiders has them, who come and go by the timetable
private:
    bool wants(int spot, const float* full, const FolkFeed& f, uint32_t& life) const;
    float walkers(int room, const FolkFeed& f) const { return folkWalkers(m_plan.rooms[(size_t)room], f.hour, f.rain); }
    bool looked(const FolkFeed& f, const Vec3& p) const;
    void arrive(const Want& w, const FolkFeed& f);
    void dress(Person& p, uint32_t seed) const;
    void sitOrStand(Person& p, int spot, uint32_t life, const FolkFeed& f);
    void setOff(Person& p, int path, int slot, uint32_t life, const FolkFeed& f);
    void board(Person& p, uint32_t key, uint32_t life);
    void walk(Person& p, const FolkFeed& f, float dt);
    void ride(Person& p, double seconds) const;
    void pose(Person& p, const FolkFeed& f);
    static const std::vector<Seat>& seats();

    bool  mayCross(int crossing, float metres) const;
    // Everybody by the four metre square they are in; the squares repeat every 256 m.
    static int  cellOf(float x, float z) { return ((int)std::floor(x * 0.25f) & 63) * 64 + ((int)std::floor(z * 0.25f) & 63); }
    template <class F> void nearTo(const Vec3& p, F f) const {
        for (int i = -1; i <= 1; ++i) for (int k = -1; k <= 1; ++k)
            for (int n : m_cells[(size_t)cellOf(p.x + 4.0f * (float)i, p.z + 4.0f * (float)k)]) f(*m_people[(size_t)n]);
    }
    void sortCells();
    std::vector<std::vector<int>> m_cells;
    std::vector<int> m_used;
    WalkNet* m_walk = nullptr;
    const RoadNet* m_roads = nullptr;

    FolkPlan m_plan;
    const StandTops* m_tops = nullptr;
    HumanRig m_mesh;
    FolkProps* m_props = nullptr;
    uint32_t m_seed = 1, m_frame = 0;
    struct FolkPinned { int look = 0; float degrees = 0.0f, rain = 0.0f, hour = 0.0f; double at = 0.0; };
    std::unordered_map<int, FolkPinned> m_pinned;             // minds: what each resident has on, by soul
    std::vector<std::unique_ptr<Person>> m_people, m_spare;
    std::unordered_map<uint32_t, Person*> m_by;
    std::vector<Want> m_want;
    Vec3  m_eyeWas;
    float m_think = 0.0f, m_hourWas = -1.0f;
    bool  m_fresh = true;
};

} // namespace pm
