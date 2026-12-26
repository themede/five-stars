// =============================================================================
//  CityEventsStage.h - what the files that set the scene of an event share.
//
//  Internal to CityEvents*.cpp. A stage function is given an EventStage and puts
//  people and things into it for this very moment; it keeps nothing. Places are given
//  in the site's space: x to the right, z along it, y up, metres.
//
//  relief: the stages know nothing of hills. They are played on the flat plan, the player
//  and the eye put down on it, and what they have made is lifted afterwards (eventland).
// =============================================================================
#pragma once
#include "CityEvents.h"
#include "../world/LandHeight.h"
#include "../world/NyHarbourKit.h"
#include "../world/Roads.h"
#include "FolkBody.h"

namespace pm {

// ---- relief: from the plan to the world, for the scenes of the events and of the seasons ----
namespace eventland {
constexpr float kHung = 4.0f;                                // higher up than this it hangs on a house, or is on its roof
float under(const Vec3& plan);                               // how much a place of the plan is lifted by
inline void lift(Vec3& p) { p.y += under(p); }
void lift(Mat4& at);                                         // uprights stay upright, what lies or has legs follows the slope
void liftSpan(Mat4& at);                                     // of eventSpan: from one lifted end to the other
void lift(EventSolid& s);                                    // down to the lowest ground under it
void lift(EventWagon& w);
void lift(EventPerson& p);
bool spans(EventThing w);
}

namespace cityevent {
using folk::mix;
using folk::unit;
using folk::both;

// A closed way round: two straights `half` long either side of the middle, `r` apart from it.
struct Lap {
    float half, r;
    float length() const { return 4.0f * half + TWO_PI * r; }
    void at(float s, Vec3& p, float& yaw) const;      // up the right side (x = r), back down the left
};

// In from a side street, down an avenue, out by another: s metres along.
struct Route {
    float half = 100, r = 9, run = 45, in = 1, out = 1;      // nodes at z = -half and half; in, out: the sides (+-1)
    float straight() const { return 2.0f * (half - r); }
    float length() const { return 2.0f * run + PI * r + straight(); }
    void at(float s, float side, Vec3& p, float& yaw) const;
    float mainFrom() const { return run + HALF_PI * r; }     // where the avenue begins
};

struct EventStage {
    const EventPlan& plan;
    const EventSite& site;
    const EventFeed& feed;
    const EventPlayState& play;
    const EventGround& ground;
    EventScene& out;
    const EventInfo& info;

    EventPhase phase;
    float  u;                    // 0..1 through this phase
    float  tau;                  // seconds since the roads were shut
    double t;                    // the movers' clock
    float  run;                  // seconds since it began to run; negative before
    float  done;                 // how much of the player's part is done, 0..1

    std::vector<EventSpot> spots;
    std::vector<size_t> whole;   // relief: things of `out` that are lifted already
    float  beat = 0.0f;          // 1: now is the moment
    Vec3   aim;

    EventStage(const EventPlan& p, const EventSite& s, const EventFeed& f, const EventPlayState& y, const EventGround& g, EventScene& o);

    bool  running() const { return phase == EventPhase::Running; }
    float secs(float hours) const { return hours * feed.hourSeconds; }
    // How far up is the i-th of n things: 0 not there, 1 standing. Built one after another, cleared the other way.
    float up(int i, int n) const;
    float up() const { return up(0, 1); }
    bool  sees(const Vec3& world, float within) const { return lengthXZ(world - feed.eye) < within; }
    float wave(float hz, float phase_ = 0.0f) const;          // -1..1 on the movers' clock
    double turns(double perSecond, double phase_ = 0.0) const { const double a = t * perSecond + phase_; return a - std::floor(a); }

    // ---- things ----
    Mat4 pose(const Vec3& l, float yaw = 0.0f, float pitch = 0.0f, float roll = 0.0f, float scale = 1.0f) const;
    void thing(EventThing w, const Mat4& at) { out.things.push_back({ w, at }); }
    // Rises out of the ground as it is put up; nothing below 0.02.
    void thing(EventThing w, const Vec3& l, float yaw = 0.0f, float risen = 1.0f, float scale = 1.0f);
    void span(EventThing w, const Vec3& a, const Vec3& b, float thick) { out.things.push_back({ w, eventSpan(site.p(a.x, a.y, a.z), site.p(b.x, b.y, b.z), thick) }); }
    // One of several that make a machine: all go up by the ground of the place it stands on.
    void part(EventThing w, Mat4 at, float by) { at.m[3][1] += by; whole.push_back(out.things.size()); out.things.push_back({ w, at }); }
    void solid(const Vec3& l, float hx, float hy, float hz);
    void light(const Vec3& l, const Vec3& col, float power, float range) { EventLight e; e.pos = site.p(l.x, l.y, l.z); e.color = col; e.power = power; e.range = range; out.lights.push_back(e); }
    void noise(CityVoiceKind k, const Vec3& l, float gain, int variant = 0);
    void puff(const Vec3& world, const Vec3& vel, float size, float alpha, bool wet, float rnd);
    void wagon(WagonKind k, const Vec3& l, float yaw, float work = 0.0f, bool flash = false, int look = 0);
    // A stream of puffs from a mouth: steam, spray, smoke that is pale.
    void plume(const Vec3& l, const Vec3& vel, float size, float grow, float alpha, int n, float life, bool wet);

    // ---- people ----
    // At a place from the moment they walk up to it to the moment they go: `i` spreads both.
    // Null when they are not there. The pointer is good until the next one.
    EventPerson* who(uint32_t id, const Vec3& l, float yaw, FolkAct act = FolkAct::Stand, EventPose pose_ = EventPose::Folk);
    EventPerson* walker(uint32_t id, const Vec3& l, float yaw, float travel, float speed, FolkCarry carry = FolkCarry::Free);
    // Paper, petals: clusters that turn as they fall from `high` over a square.
    void flutter(EventThing a, EventThing b, const Vec3& l, float spread, float high, int n, float speed);
    // The scale of a thing's height while it is put up, on any transform.
    static Mat4 grown(Mat4 at, float risen) { for (int k = 0; k < 3; ++k) at.m[1][k] *= risen; return at; }
    void crowd(float share, float eyeAt, const Vec3* look = nullptr, float reach_ = 75.0f);        // the site's standers
    void talkers(uint32_t id, const Vec3& l, float yaw);            // two of them
    float arrive(uint32_t id) const;                                 // seconds after closing
    float leave(uint32_t id) const;

    void gates();                                                     // barriers, signs and cones where roads are shut
};

typedef bool (*Prepare)(EventSite& s, const EventGround& g, int which);
typedef void (*Stage)(EventStage& s);
struct KindWork { Prepare prepare; Stage stage; };
const KindWork& work(CityEventKind k);

// ---- for prepare() ----
void nameSite(EventSite& s, const char* name);
// A stretch of a road: `at` its middle, along z of the site; shuts every link that runs in it.
bool useRoad(EventSite& s, const EventGround& g, const Vec3& from, const Vec3& to, float halfWide);
void closeRoads(EventSite& s, const EventGround& g);                 // every link in s.area, and what becomes a dead end
// Standers along both sides, `off` from the middle, one each `step` metres, looking at the middle.
void lineUp(EventSite& s, const EventGround& g, float off, float step, float from, float to, uint32_t seed, int sides = 3);
// One stretch of road between two crossings, touching neither; nothing may stand in it `need` metres either way.
bool street(EventSite& s, const EventGround& g, const Vec3& from, const Vec3& to, float line, const char* name, float need = 45);
// An open floor round `at`, hx by hz in the site's own directions; false when anything stands on it.
bool clearing(EventSite& s, const EventGround& g, const Vec3& at, float yaw, float hx, float hz);

// The files. Each kind has a prepare and a stage in one of them.
#define PM_EVENT(name) bool prepare##name(EventSite&, const EventGround&, int); void stage##name(EventStage&);
PM_EVENT(Parade) PM_EVENT(Marathon) PM_EVENT(Protest)                               // CityEventsMarch.cpp
PM_EVENT(StreetFair) PM_EVENT(FarmersMarket) PM_EVENT(FairNight) PM_EVENT(FilmShoot)     // CityEventsStalls.cpp
PM_EVENT(WaterMain) PM_EVENT(SteamPipe) PM_EVENT(HouseFire) PM_EVENT(CraneLift) PM_EVENT(PowerCut)   // CityEventsTrouble.cpp
PM_EVENT(Fireworks) PM_EVENT(BallGame) PM_EVENT(Wedding) PM_EVENT(FirstSnow)             // CityEventsShow.cpp
#undef PM_EVENT
}

// ---- bodies (CityEventsPose.cpp) ----
struct EventHeld { EventThing what; Mat4 at; };         // in body space, metres
// The body of somebody at a moment. `held`: things of the event's in their hands.
void eventPose(const EventPerson& p, double seconds, FolkPose& out, std::vector<EventPiece>& held);
// Where the feet of whoever walks or runs are, for a test: the sole on the ground, if any, in the world.
bool eventFoot(const EventPerson& p, int side, Vec3& at);
} // namespace pm
