// =============================================================================
//  StreetEvent.h - things that happen on the street without you.
//
//  The crowd walks. Traffic drives. Wildlife startles. Nothing starts a
//  scene. GTA's town is not a loop of pedestrians: it is a mugging
//  around the corner, a crash two blocks over, a fight you can walk
//  into or past. Closing the window used to throw those away because
//  they never existed.
//
//  This is that director. One live beat at a time, on a cooldown, at a
//  distance from the body - close enough to hear, far enough that it
//  is not a cutscene in your face:
//
//      Beat      mugging, crash, race, brawl. Weights shift with the
//                clock and the stars. Five-star heat does not spawn
//                a purse-snatch; night prefers the crash and the fight.
//      Witness   you walked into the radius. The scene noticed you.
//      Intervene a punch, a shot, a shove. Pays a reward once.
//      Expire    you ignored it. No cash, the street forgets.
//
//  Nobody here spawns a mesh or a cop. The readout is kind, two points,
//  age, and whether the till should move. Crowd, traffic and Wanted
//  consume those. Forcing a beat is one call, so a test does not wait
//  on the dice.
//
//  Units: metres, seconds, whole dollars. Same LH coords as the rest.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

enum class StreetBeat : int {
    None = 0,
    Mugging,
    Crash,
    Race,
    Brawl,
    Count
};

const char* streetBeatName(StreetBeat k);

struct StreetScene {
    StreetBeat kind = StreetBeat::None;
    Vec3  a;                 // first body / wreck
    Vec3  b;                 // second body / finish
    float age    = 0.0f;
    float life   = 0.0f;
    int   reward = 0;
    bool  witnessed = false;
    bool  resolved  = false;
};

struct StreetConfig {
    float cooldown = 14.0f;    // seconds after a scene dies
    float firstWait = 4.0f;    // silence at the start of a day
    float spawnMin = 18.0f;    // metres from the player
    float spawnMax = 42.0f;
    float noticeR  = 7.5f;     // walk-in radius
    float lifeMug  = 22.0f;
    float lifeCrash = 16.0f;
    float lifeRace = 20.0f;
    float lifeBrawl = 18.0f;
};

class StreetDirector {
public:
    StreetConfig cfg;

    void reset(uint32_t seed = 0x57EE7u);

    // Hours 0..24, the same clock lighting already uses.
    void setClock(float hours24);
    float clock() const { return m_hours; }

    // One frame. `stars` is the wanted count: high heat suppresses
    // a mugging and a race, not a crash (the wreck already happened).
    void update(float dt, const Vec3& player, int stars);

    bool live() const { return m_scene.kind != StreetBeat::None; }
    const StreetScene& scene() const { return m_scene; }
    StreetBeat kind() const { return m_scene.kind; }
    float cool() const { return m_cool; }

    // Player walked into the radius. True once, the first time.
    bool notice(const Vec3& player);

    // A punch or a shot in the scene. Pays once. False if nobody
    // was there, or you already collected.
    bool intervene();

    // One-shot cash from the last intervene. 0 if nothing pending.
    int consumeReward();

    // Tests and `-street`: pin a beat next to the body. False if one
    // is already live.
    bool force(StreetBeat k, const Vec3& at);

    const char* prompt() const { return m_prompt; }

private:
    uint32_t rnd();
    float    rnd01();
    StreetBeat pick(int stars);
    void begin(StreetBeat k, const Vec3& player);
    void stand();
    void clear();
    void refreshPrompt();
    float lifeOf(StreetBeat k) const;
    int   payOf(StreetBeat k) const;

    StreetScene m_scene;
    float m_cool = 0.0f;
    float m_hours = 15.0f;
    int   m_stars = 0;
    int   m_pending = 0;
    uint32_t m_rng = 0x57EE7u;
    char  m_prompt[48] = {};
};

} // namespace pm
