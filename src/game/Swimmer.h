// =============================================================================
//  Swimmer.h - a body in the water.
//
//  This is to the water engine what CarPlay is to the vehicle engine: the layer
//  that makes a person part of it. src/world/Water knows nothing about people,
//  and Character knows nothing about water; everything that joins the two is
//  here.
//
//  The model is buoyancy, not a swimming animation with physics painted on:
//
//    * A body is 78 kg of roughly 985 kg/m^3, which is LESS than sea water. A
//      person floats - with about four percent of themselves above the surface,
//      which is exactly why floating means "face just clear of the water".
//    * The lungs are the ballast. Holding a full breath adds two and a half
//      litres of displacement; breathe out and the same body sinks. So diving
//      is not a button that moves you down, it is an exhale plus a kick, and
//      staying down costs air.
//    * Depth decides the phase, and the depth is the SEA BED's, not a trigger
//      volume: you wade while your feet reach, and you swim when they do not.
//      A hop over the basin is not a swim until the feet meet the surface -
//      the column of water under the body is not the body being in it.
//
//  What comes out of it, for everything else to read:
//      phase()      Dry / Wading / Surface / Under
//      state()      everything the swim pose solver needs
//      breath()     0..1, and running out of it forces a surface
//
//  The controller keeps steering the XZ the whole time - a swimmer turns toward
//  where they are going exactly like a runner does, only slower. What this owns
//  is the height, through Character::setFloating.
// =============================================================================
#pragma once
#include "../core/Math.h"
#include "Character.h"

namespace pm {

class Water;

enum class SwimPhase : int { Dry = 0, Wading, Surface, Under };
const char* swimPhaseName(SwimPhase p);

struct SwimConfig {
    float mass        = 78.0f;    // kg
    float bodyDensity = 985.0f;   // kg/m^3, lungs full - lighter than sea water
    float lungVolume  = 0.0026f;  // m^3 of swing between a full and empty chest
    float standHeight = 1.78f;    // crown to heel
    float centreHeight = 0.95f;   // centre of volume above the feet, standing

    // Where the feet stop reaching. Hysteresis, or the body would flicker
    // between wading and swimming on every wave.
    float swimDepth   = 1.42f;
    float standDepth  = 1.15f;

    float strokeThrust = 4.2f;    // m/s^2 a stroke can push with
    float kickThrust   = 3.4f;    // m/s^2 the legs give, vertically
    float diveThrust   = 5.0f;    // m/s^2 of a duck dive, on top of the exhale
    float dragArea     = 0.16f;   // Cd * frontal area, prone, m^2
    float dragAreaUp   = 0.55f;   // ... and upright, treading water

    float breathHold   = 26.0f;   // seconds of air at rest
    float breathRecover = 3.2f;   // seconds to refill at the surface
    float panicBreath  = 0.16f;   // below this the body surfaces whatever you ask

    // The medium the controller is told about, at the surface and wading.
    float swimSpeedScale = 0.30f;
    float swimTurnScale  = 0.55f;
    float swimAccelScale = 0.35f;
};

// Everything the swim pose solver needs. The same idea as CharacterState: the
// animation is handed a description of the body, never the machine that made it.
struct SwimState {
    SwimPhase phase = SwimPhase::Dry;
    Vec3  centre;                 // world position of the body's centre of volume
    float yaw = 0.0f;
    float pitch = 0.0f;           // + = head up; a diving body points down
    float roll = 0.0f;            // the roll of a crawl stroke
    Vec3  velocity;
    float speed = 0.0f;
    float stroke = 0.0f;          // 0..1 through the stroke cycle
    float strokeRate = 0.0f;      // Hz
    float submersion = 0.0f;      // 0 = chest clear of the water, 1 = fully under
    float depth = 0.0f;           // metres of water above the head, 0 at the surface
    float waterDepth = 0.0f;      // sea bed depth under the body
    float surfaceY = 0.0f;        // the wave height here, right now
    float breath = 1.0f;          // 1 = full lungs
    float effort = 0.0f;          // 0..1, drives how hard the stroke looks
    float glide = 0.0f;           // 0..1, arms locked overhead after a push
    float prone = 0.0f;           // 0 = upright, treading water; 1 = flat out
    float centreHeight = 0.95f;   // where the centre sits above the feet, standing
    bool  underwater = false;     // head under the surface
    bool  panicking = false;      // out of air, going up whatever the player says
};

struct SwimInput {
    Vec3  moveDir;                // world, the same vector the controller gets
    bool  sprint = false;
    bool  dive = false;           // dive / swim down
    bool  ascend = false;         // kick for the surface
};

class Swimmer {
public:
    void init(const Water* water);
    void reset();

    // The body in the water. Depths at which the feet stop reaching follow
    // the legs, so a short person starts swimming sooner than a tall one in
    // the same surf - which is what actually happens.
    void setBody(const Physique& p);

    // Runs before the controller's own update: it decides the medium the
    // controller moves in and the height it writes.
    void update(float dt, Character& body, const SwimInput& in);

    // Splash, wake and bubbles are events the water engine draws. They are
    // emitted through a non-const pointer given here, so the simulation half
    // stays const - the swimmer READS the sea and TELLS it what it disturbed.
    void setEffects(Water* w) { m_fx = w; }
    void handContacts(float dt, const Vec3& left, const Vec3& right);

    SwimPhase phase() const { return m_st.phase; }
    bool  inWater() const { return m_st.phase != SwimPhase::Dry; }
    // True once the feet are off the bottom: from here the swim pose owns the
    // body, exactly the way the knockdown solver owns a body that is down.
    bool  swimming() const { return m_st.phase == SwimPhase::Surface ||
                                    m_st.phase == SwimPhase::Under; }
    float breath() const { return m_st.breath; }
    const SwimState& state() const { return m_st; }

    // The single frame the feet found the bed again. Speed and how flat
    // the body still was are what decide whether standing up is a step
    // or a trip: a crawl onto a beach is not the same as treading out
    // of a pool.
    struct Exit {
        float speed = 0.0f;
        float prone = 0.0f;
    };
    bool consumeStoodUp(Exit* out = nullptr) {
        if (!m_stoodUp) return false;
        if (out) *out = Exit{ m_exitSpeed, m_exitProne };
        m_stoodUp = false;
        return true;
    }

    SwimConfig cfg;

private:
    float volume() const;         // displacement right now, lungs included
    float halfHeight() const;     // vertical half extent, prone to upright

    const Water* m_water = nullptr;
    Water* m_fx = nullptr;
    SwimState m_st;
    float m_lungs = 1.0f;         // 0 = emptied out, 1 = full
    float m_prone = 0.0f;         // 0 = upright treading, 1 = flat out swimming
    float m_vy = 0.0f;            // vertical velocity, the one thing we integrate
    float m_strokeDist = 0.0f;    // distance travelled, the stroke's clock
    float m_enterSplash = 0.0f;   // debounce, so entering splashes once
    struct HandContact { Vec3 prev; float clearance = 0; bool armed = false; };
    HandContact m_hand[2];
    float m_wakePhase = 0.f;
    float m_sandCredit = 0.f;
    bool m_holdDepth = false;
    float m_holdY = 0.f;
    bool  m_stoodUp = false;
    float m_exitSpeed = 0.0f;
    float m_exitProne = 0.0f;
    Spring1 m_pitch, m_roll;
};

} // namespace pm
