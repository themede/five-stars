// =============================================================================
//  NySeasonsLifeStage.h - what the files of NySeasonsLife share, and nobody else.
//
//  A show is a function that is given a LifeStage and puts people and things into the
//  scene for this very moment. here() is how it asks whether somebody is there: the hour
//  wants them, but they come and go only when the player does not look.
// =============================================================================
#pragma once
#include "CityEventsStage.h"
#include "NySeasonsLife.h"

namespace pm {

struct LifeStage {
    NySeasonsLife&        life;
    const NySeasons&      seasons;
    const SeasonLifeFeed& f;
    SeasonScene&          out;
    int    yday;
    double t;
    float  hour;

    LifeStage(NySeasonsLife& l, const NySeasons& s, const SeasonLifeFeed& feed)
        : life(l), seasons(s), f(feed), out(l.m_scene), yday(seasonYearDay(feed.day)), t(feed.seconds), hour(feed.hour) {}

    const SeasonSquares& squares() const { return life.m_squares; }
    const std::vector<int>* cell(float x, float z) const;     // the places in the 40 m round there that matter to anybody
    float since() const { return life.m_since; }              // since the player joined in
    const EventGround& ground() const { return life.m_ground; }
    bool  between(float from, float to) const { return from <= to ? hour >= from && hour < to : hour >= from || hour < to; }
    bool  close(const Vec3& p, float within) const { return lengthXZ(p - f.eye) < within; }
    bool  sees(const Vec3& p, float r = 1.2f) const;
    // Is this one there now? `want`: by the hour they would be.
    bool  here(uint32_t id, const Vec3& at, bool want, float r = 1.2f);
    // Does a body fit there? Asked of the district once for everybody.
    bool  fits(uint32_t id, Vec3& at, float r = .28f);
    bool  paved(const Vec3& p, float inset = .12f) const;      // on a block, not on a roadway
    float clock(double period, double phase = 0.0) const { const double a = t / period + phase; return (float)(a - std::floor(a)); }

    SeasonPerson& person(uint32_t id, const Vec3& at, float yaw, SeasonPose pose = SeasonPose::None, FolkAct act = FolkAct::Stand);
    SeasonPerson& child(uint32_t id, const Vec3& at, float yaw, SeasonPose pose = SeasonPose::None, FolkAct act = FolkAct::Stand);
    static void   walks(SeasonPerson& p, float travel, float speed, bool run = false);
    void thing(SeasonThing w, const Vec3& at, float yaw = 0.0f, float scale = 1.0f);
    void thing(SeasonThing w, const Mat4& at) { out.things.push_back({ w, at }); }
    void piece(EventThing w, const Vec3& at, float yaw = 0.0f, float scale = 1.0f);
    void puff(const Vec3& at, const Vec3& vel, float size, float alpha, bool wet = false, float rnd = .5f);
    void light(const Vec3& at, const Vec3& col, float power, float range);
    void noise(CityVoiceKind k, const Vec3& at, float gain, uint32_t id, int variant = 0);
    void solid(const Vec3& centre, const Vec3& half) { out.solids.push_back({ centre, half }); }
    // From a to b, as long as it is: for a rope or a kite's string.
    void rope(const Vec3& a, const Vec3& b);
    // Whatever drifts down through a crown or over a square: `n` handfuls, `high` metres of fall.
    void drift(SeasonThing w, const Vec3& foot, float spread, float high, int n, float speed, uint32_t seed);
    // People round a floor who look at its middle.
    void ring(const SeasonSquare& q, float out_, int n, uint32_t id, bool want, uint8_t talk, const SeasonThing* hats = nullptr, int nhats = 0,
              SeasonPose pose = SeasonPose::None);
};

// ---- a closed way with round corners inside a floor: where one is after s metres -----------------
struct Rounded {
    float hx, hz, r;
    float length() const { return 4.0f * (hx - r) + 4.0f * (hz - r) + TWO_PI * r; }
    void  at(float s, Vec3& p, float& yaw) const;            // against the clock, seen from above; in the floor's axes
};

namespace seasonlife {
using folk::both;
using folk::mix;
using folk::unit;
constexpr float kIce = .074f + .058f;                        // the ice over the ground, the blade under the sole

// The table of who stands by what (NySeasonsLifeCast.cpp).
enum RowBits : uint8_t {
    Kid = 1,
    ByWidth = 2,
    Shelf = 4,
    Runs = 8,
    Dusk = 16
}; // ByWidth: x is in half widths of the thing; Runs: round it, x and z are the radii
struct Row {
    SeasonItem  at;
    float       share, from, to;
    float       x, z, yaw;                                   // in the thing's axes; yaw 0 looks where it looks, PI at it
    SeasonPose  pose;
    FolkAct     act;
    SeasonThing hand, hat;
    uint8_t     bits;
};
const std::vector<Row>& rows();
const std::vector<int>& rowsOf(SeasonItem i);

// What they say (NySeasonsLifeWords.cpp).
const char* line(uint8_t set, uint32_t pick);
int         lines(uint8_t set);
const char* sweet(uint32_t pick);

// ---- shows ----
void ice(LifeStage& st, const SeasonSquare& q, int which, bool closed);                 // NySeasonsLifeIce.cpp
void carols(LifeStage& st);
void lighting(LifeStage& st, const SeasonSquare& q, int which, float count, float since, const Vec3& box);
void lastNight(LifeStage& st, float ball);                                             // NySeasonsLifeNight.cpp
void dragon(LifeStage& st, bool mine);
Vec3 dragonBearer(const SeasonSquare& q, double t, int i, float& yaw, float* travel = nullptr);
constexpr int kBearers = 10;
bool dragonDances(int yday, float hour);
void procession(LifeStage& st);                                                        // colours, votes, the pennant: round a green
void crews(LifeStage& st);
void weatherPlay(LifeStage& st);                                                       // what drifts, sprays and steams by the things near
// How fast and how far round a lane of the rink somebody is.
struct Lane { float in, speed; int n; };
const Lane& lane(int i);
constexpr int kLanes = 4;
}

} // namespace pm
