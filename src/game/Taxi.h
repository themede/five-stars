// =============================================================================
//  Taxi.h - a fare, not a car.
//
//  The town already has traffic and a player car. Neither of those is a taxi.
//  A taxi is the contract between a passenger and a cab: a wave, a destination
//  from a directory, a meter that ticks in cash, a skip that warps you there
//  for a surcharge, and a drop-off. The chassis that actually moves is whoever
//  owns it. This file answers:
//
//      Is there a cab I can wave at?
//      Will they take me, given the stars and the cash in the pocket?
//      What does the ride cost right now?
//      Are we there yet?
//
//  States:
//
//      Idle       no contract
//      Hailing    a cab is assigned and closing on the wave
//      Boarding   cab is stopped, waiting for the body to sit
//      Riding     meter running, cab advancing
//      Arrived    doors open, fare due
//      Refused    stars, cash, no cab, or nowhere to go
//
//  The meter is the old one: flag drop + distance + waiting time. Skip-journey
//  is the warp - pay the remaining kilometres at a surcharge and appear there.
//  Nobody here draws a cab or a HUD. Units: metres, seconds, dollars.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

enum class TaxiPhase : int {
    Idle = 0,
    Hailing,
    Boarding,
    Riding,
    Arrived,
    Refused
};

enum class TaxiRefuse : int {
    None = 0,
    NoCab,
    TooHot,     // stars above what a driver will swallow
    Broke,      // cannot cover the flag drop
    NoDest,     // every stop is the kerb you are already on
    Busy        // already in a fare (phase is left alone)
};

const char* taxiPhaseName(TaxiPhase p);
const char* taxiRefuseName(TaxiRefuse r);

// A named drop-off. The game fills the directory; this module only picks.
struct TaxiStop {
    char  name[32] = {};
    Vec3  pos;
    float radius = 5.0f;        // how close counts as "there"
};

// A cab, as far as a fare is concerned. Pose and wrecked/free are the
// caller's. We only store the id we hired.
struct TaxiCab {
    int   id = -1;
    Vec3  pos;
    float yaw = 0.0f;
    bool  free = true;
    bool  wrecked = false;
};

struct TaxiConfig {
    float hailRadius   = 28.0f;
    float stopRadius   = 3.4f;    // how close to the wave the cab parks
    float boardRadius  = 5.2f;    // how close the body has to be to sit
    float approach     = 11.0f;   // m/s closing on a hail
    float cruise       = 14.0f;   // m/s on a fare
    float flagDrop     = 3.50f;
    float perKm        = 1.85f;
    float perSecWait   = 0.18f;   // stuck in traffic
    float perSecMove   = 0.04f;   // slow tick while rolling
    float skipMul      = 1.70f;   // remaining kilometres, skip-journey
    int   maxStars     = 2;       // 3+ and they will not stop
    float minHop       = 8.0f;    // a dest closer than this is not a ride
};

class Taxi {
public:
    TaxiConfig cfg;

    void reset();

    void clearStops();
    bool addStop(const char* name, const Vec3& pos, float radius = 5.0f);
    int  stopCount() const { return m_nStop; }
    const TaxiStop* stop(int i) const;
    int  findStop(const char* name) const;
    int  nearestStop(const Vec3& p, int except = -1) const;

    // Wave. `dest` < 0 means "nearest stop that is not here".
    // Returns why it failed, or None. On success the cab is hired.
    TaxiRefuse hail(const Vec3& player, const TaxiCab* cabs, int n,
                    int dest, int stars, float cash);

    // Cycle the directory while waiting to sit, or tell the driver a new
    // place during the ride. Skips the stop you are standing on.
    bool cycleDest(int dir, const Vec3& from);

    // Sit down. False if the body is still too far from the cab.
    bool board(const Vec3& player);

    // Wave them off before sitting. No fare.
    void cancel();

    // Skip-journey: warp to the dest, charge the surcharge, close the fare.
    // `cash` is deducted. `outPos` is where the body should appear.
    bool skip(float& cash, Vec3& outPos);

    // Pay the meter at the kerb. False if short.
    bool pay(float& cash);

    // Optional polyline the cab should follow. Without one the aim is a
    // straight line to the dest - enough for a yard, not a city.
    void setWaypoints(const Vec3* pts, int n);

    // Where the cab will really stop, when that is a lane and not the kerb the
    // passenger stands on.
    void setHailPoint(const Vec3& p) { m_hailAt = p; }
    // Metres of road left, from whoever drives. Below zero: as the crow flies.
    void setRouteLeft(float m) { m_routeLeft = m; }

    // One frame. `cabPos` is where the hired cab actually is. `moving`
    // is "the wheels are turning" - a jam ticks waiting time.
    void update(float dt, const Vec3& cabPos, bool moving);

    // Integrate a kinematic cab toward aim() and call update(). Tests and
    // a stub cab in the world use this so they do not need the traffic graph.
    void drive(float dt, Vec3& cabPos, float& yaw);

    Vec3  aim() const;
    float desiredSpeed() const;

    TaxiPhase  phase() const { return m_phase; }
    TaxiRefuse refuse() const { return m_refuse; }
    int   cabId() const { return m_cab; }
    int   destIndex() const { return m_dest; }
    const char* destName() const;
    Vec3  destPos() const;
    float meter() const { return m_meter; }
    float lastFare() const { return m_lastFare; }
    float travelled() const { return m_travelled; }
    float remain() const;
    float quote() const;          // flag + distance, no clock
    float skipFare() const;
    float eta() const;
    float progress() const;       // 0..1 along the fare
    bool  seated() const { return m_phase == TaxiPhase::Riding; }
    bool  hired() const;
    const char* prompt() const { return m_prompt; }

private:
    void copyName(char* dst, int n, const char* src) const;
    void refreshMeter();
    void refreshPrompt();
    void pickAutoDest(const Vec3& from);
    bool destUsable(int i, const Vec3& from) const;
    void closeFare(float paid);
    Vec3 currentAim() const;

    TaxiPhase  m_phase = TaxiPhase::Idle;
    TaxiRefuse m_refuse = TaxiRefuse::None;
    int   m_cab = -1;
    int   m_dest = -1;
    Vec3  m_hailAt;
    Vec3  m_cabPos;
    float m_meter = 0.0f;
    float m_lastFare = 0.0f;
    float m_travelled = 0.0f;
    float m_waitT = 0.0f;
    float m_moveT = 0.0f;
    bool  m_haveCabPos = false;

    static const int kMaxStops = 12;
    static const int kMaxWp = 8;
    TaxiStop m_stops[kMaxStops];
    int m_nStop = 0;

    Vec3 m_wp[kMaxWp];
    int  m_nWp = 0;
    int  m_atWp = 0;

    float m_routeLeft = -1.0f;

    char m_prompt[64] = {};
};

} // namespace pm
