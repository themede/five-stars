// =============================================================================
//  Wanted.h - stars, a search, and the cops who run it.
//
//  The town already knew how to punch, fire and crash. Heat is the number
//  that remembers: a 0..5 wanted level that IS the crime, not a decoration.
//  A shot in an empty field is a clap that dies. The same shot in a square
//  of witnesses is a star. A wall between the bang and an ear is Hearing's
//  number. Hide (leave the search, go indoors) and the heat cools; stand
//  in the circle and it does not.
//
//  Cops are the missing body. Stars used to be a title-bar integer. Now
//  they are units with a last-known, a cone and a line of sight. They
//  spawn on the ring, chase what they last saw, search when they lose it,
//  and a grab in reach is BUSTED - the precinct, the heat gone. WASTED
//  is a different machine (src/game/Wasted.h); this one is the police.
//
//  report() is the blotter. update(dt, hidden) is the clock the tests
//  already drive. setPursuit() is what lets the cops actually run - tests
//  that never call it never grow a unit, so a heat check stays a heat check.
//
//  Units: metres, seconds. Same LH coords as the rest of the engine.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"
#include "../audio/Hearing.h"

namespace pm {

enum class Crime : int {
    Discharge = 0,  // a shot that was heard
    Assault,
    Murder,
    Property,
    Reckless,       // a bumper, not a fist
    CopHit,
    CopKill,
    Count
};

enum class CopState : int { Arrive = 0, Chase, Search, Arrest };
enum class WantedEnd : int { None = 0, Busted };

struct Witness {
    Vec3 pos;
};

struct Cop {
    Vec3     pos;
    float    yaw = 0.0f;
    Vec3     vel;
    CopState state = CopState::Arrive;
    float    age = 0.0f;
    float    searchT = 0.0f;
    bool     seeing = false;
};

struct WantedSettings {
    float hold     = 8.0f;     // seconds after a crime before heat bleeds
    float cool     = 0.038f;   // heat / s in the open once hold is over
    float hideMul  = 4.2f;     // hidden cools this many times faster
    float hearRange  = 48.0f;
    float hearThresh = 0.16f;
    float unheard    = 0.18f;  // share of a crime nobody heard
    float searchBase = 22.0f;
    float searchStar = 8.0f;

    bool  autoSpawn = true;
    float sightCos  = 0.40f;
    float arrestR   = 1.45f;
    float arrestMaxSpeed = 5.5f;
    float spawnMin  = 22.0f;
    float spawnMax  = 42.0f;
    float streamR   = 88.0f;
    float linger    = 0.70f;
    float endHold   = 2.35f;
};

// How hot the crime itself is, before witnesses. The table the tests read.
float crimeHeat(Crime c);
const char* crimeName(Crime c);

class Wanted {
public:
    WantedSettings cfg;

    void reset();

    // Walls sit in Hearing's units. The pointer is kept, not copied.
    void setWalls(const HearWall* walls, int count);

    // Where BUSTED sends the body. Hospital is Wasted's job.
    void setStations(const Vec3& hospital, const Vec3& precinct);
    const Vec3& precinct() const { return m_precinct; }

    // A crime at `where`. Returns how many ears actually heard it.
    // `severity` is 0..1 of how hard it landed - a tap is not a knockout.
    int report(Crime c, const Vec3& where, const Witness* ears, int n,
               float severity = 1.0f);

    // They saw you. Last-known snaps, the hold restarts.
    void spotted(const Vec3& p);

    // Hand the body to the chase. Without this, update() is only heat -
    // which is what a module test wants.
    void setPursuit(const Vec3& player, const Vec3& vel, float yaw, bool driving);

    void update(float dt, bool hidden);
    // Where CityPolice decides, instead of the two above: this only shows what they know.
    void follow(int stars, bool seen, bool searching, const Vec3& known) {
        if (ending()) return;
        if (m_nCops) clearCops();
        m_stars = stars; m_heat = (float)stars; m_seen = seen; m_searching = searching; m_lastKnown = known;
    }

    int   stars() const { return m_stars; }
    float heat() const { return m_heat; }
    Crime lastCrime() const { return m_lastCrime; }
    Vec3  lastKnown() const { return m_lastKnown; }
    bool  inSearch(const Vec3& p) const;
    float searchRadius() const;
    float sinceCrime() const { return m_since; }

    bool  seen() const { return m_seen; }
    bool  searching() const { return m_searching; }
    bool  busted() const { return m_end == WantedEnd::Busted; }
    bool  ending() const { return m_end != WantedEnd::None; }
    bool  endingReady() const { return ending() && m_endAge >= cfg.endHold; }
    float endingAge() const { return m_endAge; }
    float loseProgress() const;
    int   copCount() const { return m_nCops; }
    const Cop& cop(int i) const { return m_cops[i]; }
    Cop&       cop(int i)       { return m_cops[i]; }
    Vec3  respawnPoint() const { return m_precinct; }

    void beginBust();
    void finishEnding();

    // Tests: pin a unit so a sight check is not a spawn lottery.
    void clearCops();
    void placeCop(const Vec3& pos, float yaw);

    static constexpr int kMaxCops = 8;

private:
    void  refreshStars();
    float rnd01();
    int   quota(int s) const;
    float sightRange(int s) const;
    float copSpeed(int s, CopState st) const;
    bool  copSees(const Cop& c, const Vec3& target) const;
    bool  blocked(const Vec3& p) const;
    void  spawnOne();
    void  syncCops(float dt);
    void  thinkCop(int i, float dt);
    void  stepCop(Cop& c, const Vec3& dest, float speed, float dt);

    float m_heat = 0.0f;
    int   m_stars = 0;
    Crime m_lastCrime = Crime::Discharge;
    Vec3  m_lastKnown;
    float m_since = 1.0e9f;
    float m_hideAge = 0.0f;

    const HearWall* m_walls = nullptr;
    int m_nWalls = 0;

    Vec3  m_hospital;
    Vec3  m_precinct;

    bool  m_havePlayer = false;
    Vec3  m_player;
    Vec3  m_playerVel;
    float m_playerYaw = 0.0f;
    bool  m_driving = false;

    bool  m_seen = false;
    bool  m_searching = false;
    float m_linger = 0.0f;

    WantedEnd m_end = WantedEnd::None;
    float     m_endAge = 0.0f;

    Cop      m_cops[kMaxCops];
    int      m_nCops = 0;
    uint32_t m_rng = 0xC005u;
};

} // namespace pm
