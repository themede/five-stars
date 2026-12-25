// =============================================================================
//  AirReact.h - nothing underneath: the flight, and what the landing makes of it.
//
//  Two halves. While the ground is far the body fights for something to hold
//  on to: the arms windmill (against the way the trunk is turning, which is
//  the one thing in the air that really does turn it back), the legs run. When
//  the ground is about half a second off it stops fighting and gets ready: the
//  feet go to where the body is going to come down, a little ahead of it, the
//  knees unlock, the arms come out. If the body has turned so far over that
//  the feet cannot make it, the hands go out instead and the fall belongs to
//  FallReact.
//
//  Then the feet meet the ground and the speed has to go somewhere:
//
//      Absorb     the legs take all of it: a squat, and up again, walking on;
//      Roll       too much for the legs but there is speed along the ground to
//                 turn it into: the legs take a part, the shoulder and the back
//                 the rest (RollPath, session E's, entered at the feet);
//      Buckle     too much and nowhere to put it: the knees give, the body
//                 goes on down over them, and FallReact catches what is left;
//      Break      nobody walks away from this one. The legs fold at once and
//                 the body stays where it is.
//
//  Which one it is follows from the speed into the ground, the speed along it,
//  and what these legs can take: mass, health, a limp. The choice is written
//  down in BodyLanding together with what every part took, for the wounds.
// =============================================================================
#pragma once
#include "FallKit.h"
#include "Dive.h"

namespace pm {

enum class LandingKind : uint8_t { None, Absorb, Roll, Buckle, Break, Flat };
const char* landingName(LandingKind k);

struct BodyLanding {
    LandingKind kind = LandingKind::None;
    float down = 0.0f;               // m/s into the ground as it was met
    float along = 0.0f;              // m/s along it
    float tilt = 0.0f;               // rad from upright then
    float height = 0.0f;             // m fallen, from the highest point
    float airTime = 0.0f;            // s in the air
    float upAfter = -1.0f;           // s from the touch to being on the feet, -1 = not (yet)
    bool  staysDown = false;         // will not get up by himself: read by the getting up
    float leg[2] = { 0, 0 };         // 0..1 what each leg lost: add to the limp
    ImpactLog impact;                // what each part took, from the touch on
};

class AirReact : public BodyBehaviour {
public:
    void init(const HumanRig& rig, const Physique& phys, uint32_t seed = 1u);

    BodyMode mode() const override { return BodyMode::Air; }
    void begin(const BodySense& s, const BodyEvent& why) override;
    BodyMode update(const BodySense& s, float dt, BodyGoal& goal) override;

    enum class Phase : uint8_t { Flail, Ready, Absorb, Roll, Buckle };
    Phase phase() const { return m_phase; }
    const BodyLanding& landing() const { return m_land; }
    // What these legs can take without letting go, m/s into the ground.
    float legSpeed(const BodySense& s) const;
    // The choice itself, on its own so that a test can ask it.
    LandingKind choose(const BodySense& s, float down, float along, float tilt) const;
    // Seconds until the feet arrive, on the present path.
    float timeToFeet(const BodySense& s) const;
    // On his feet again after a landing with staysDown (healed, helped up, a
    // new life): call it, or the next fall is taken for the end of that one.
    void forget() { m_land = BodyLanding(); }

private:
    void flail(const BodySense& s, float dt, fallkit::Shape& o);
    void ready(const BodySense& s, float t, BodyGoal& goal);
    BodyMode absorb(const BodySense& s, float dt, BodyGoal& goal);
    BodyMode roll(const BodySense& s, float dt, BodyGoal& goal);
    BodyMode buckle(const BodySense& s, float dt, BodyGoal& goal);
    void touch(const BodySense& s);
    static bool feetTouch(const BodySense& s);
    float rnd01();

    const HumanRig* m_rig = nullptr;
    Physique  m_phys;
    fallkit::Ease m_ease;
    Pose      m_want, m_from;
    RollPath  m_roll;
    BodyLanding m_land;
    Phase     m_phase = Phase::Flail;

    float m_clock = 0.0f;
    float m_delay = 0.12f;
    float m_topY = 0.0f;             // the highest the body has been
    float m_wheel = 0.0f;            // rad, where the windmill is
    float m_run = 0.0f;              // rad, where the running legs are
    float m_ready = 0.0f;            // 0 flailing .. 1 set for the landing
    float m_since = 0.0f;            // s since the feet touched
    float m_legLen = 0.0f;           // m the legs are held at now
    float m_low = 0.0f;              // m, how low the squat goes
    float m_steady = 0.0f;           // s standing quietly after it
    float m_agoFree = 0.0f, m_leftFree = 0.0f;      // s since that frame, and how far off the ground was then
    Vec3  m_velBefore;               // the com's speed last frame: the landing's
    float m_yaw = 0.0f;
    bool  m_wasUp = false;           // the feet had left the ground at all
    uint32_t m_rng = 1u;
};

} // namespace pm
