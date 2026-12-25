#pragma once
// =============================================================================
//  StateGuard.h - the second line of defence against a value that is not a
//  number.
//
//  A NaN never goes away by itself. One of them in the player's velocity is in
//  the camera on the same frame, in the wind on the next, in the wetness, the
//  grip, the body heat and the exposure right after that, and the session is
//  over even though nothing crashed. The bug that makes one belongs fixed where
//  it is made; this class is for the next one, the one nobody has met yet.
//
//  It keeps the last healthy state of the player, of everybody in the crowd, of
//  the camera and of the weather. After each stage of the frame it asks whether
//  they are all still numbers. If one is not, it puts that one back and writes
//  to a log WHICH stage broke it - by the end of the frame it is too late to
//  tell, because everything is broken by then.
//
//  A healthy frame costs a few thousand comparisons and one copy of the poses.
// =============================================================================
#include <string>
#include <vector>
#include "BodyHeat.h"
#include "Crowd.h"
#include "../damage/Wound.h"
#include "../render/Camera.h"
#include "../world/Weather.h"

namespace pm {

class StateGuard {
public:
    // Everything that is the player's body, in one place.
    struct Player {
        Character&  ctrl;
        Locomotion& loco;
        Knockdown&  fall;
        Melee&      fists;
        Pose&       pose;
        float&      health;
        BodyWounds& wounds;
        BodyHeat&   heat;
    };

    // The log is only created when there is something to write, and always
    // appended to: a restart must not eat the evidence.
    StateGuard(const Player& p, Crowd& crowd, Weather& weather, ThirdPersonCamera& cam,
               const char* logPath = "state_guard.log");

    // Start of a frame: what is there now is healthy, remember it.
    void begin(float dt);

    // `stage` has just run. Returns true if the PLAYER had to be put back, so
    // that whoever else keeps state about them (a jump, a climb) can drop it.
    bool after(const char* stage);

    int repairs() const { return m_repairs; }

private:
    struct Kept {                   // one person in the crowd
        Character ctrl;
        Pose      pose;
        Vec3      steer;
        float     health = 100.0f;
    };
    void report(const char* stage, const char* who, int index, const char* what);

    Player             m_p;
    Crowd&             m_crowd;
    Weather&           m_weather;
    ThirdPersonCamera& m_cam;
    std::string        m_path;

    Character         m_ctrl;
    Pose              m_pose;
    float             m_health = 100.0f;
    BodyWounds        m_wounds;
    BodyHeat          m_heat;
    std::vector<Kept> m_people;
    ThirdPersonCamera m_camKept;
    Weather           m_weatherKept;
    float             m_weatherAge = 1.0e9f;   // seconds since it was copied

    long long m_frame = 0;
    double    m_time = 0.0;
    float     m_dt = 0.0f;
    int       m_repairs = 0;
};

} // namespace pm
