// =============================================================================
//  Character.h - movement controller with momentum.
//
//  The character does NOT strafe: it turns toward the input direction and the
//  velocity follows the facing. Turn rate falls off from a standstill pivot,
//  through a walking arc, to a running one. A walk used to inherit almost
//  the pivot rate, which is what tied the legs in a knot. This is what
//  gives movement weight instead of the usual "instantly snap to input" feel.
// =============================================================================
#pragma once
#include "../core/Math.h"
#include "Physique.h"

namespace pm {

// Everything the animation system needs to know about the body this frame.
struct CharacterState {
    Vec3  pos;                 // feet level, y = 0 on the plane
    float yaw = 0;             // facing
    Vec3  velocity;            // world space, XZ
    float speed = 0;
    float angVel = 0;          // rad/s, + = turning right
    Vec3  accel;               // world space, smoothed
    float accelFwd = 0;        // along the facing
    float accelSide = 0;
    float sideVel = 0;         // leftover across the feet, + right, m/s
    float speedNorm = 0;       // 0..1 over the full speed range
    float maxSpeed = 6.2f;
    bool  hasInput = false;
    float inputYaw = 0;
    float turnError = 0;       // signed angle between facing and input
    float crouch = 0;          // 0 upright, 1 fully lowered
};

struct MoveConfig {
    float walkSpeed   = 1.45f;
    float jogSpeed    = 3.30f;
    float sprintSpeed = 6.20f;

    float accelGround = 9.0f;     // m/s^2 when speeding up
    float brake       = 13.0f;    // m/s^2 a walk can shed
    // A sprint is not a walk with the same brake. The mass is still
    // going and the feet have to take it in plants, so the release
    // at speed is a fraction of the walk stop. That is the extra
    // two strides after you let go of the stick.
    float coast       = 0.42f;
    // The other end of the same plant. Full accel is what the other
    // foot can push once it is down. Until then the stance leg only
    // has so much, so the first metre is lazy.
    float depart      = 0.30f;
    float departRun   = 0.55f;    // somebody told to run throws himself into it
    // Across the feet is a different plant from along them. The planted foot
    // does two things with the old heading: it turns most of the speed the
    // way the body now faces (carry, up to what a sole can push sideways) and
    // takes the rest out (cut). Dry ground leaves no slide to look at; ice does.
    float cutWalk     = 9.0f;     // m/s^2
    float cutRun      = 15.0f;
    float carry       = 0.92f;    // share of a turn the speed follows at once
    float plantAccel  = 20.0f;    // m/s^2 a runner's feet can do in all; past a good
                                  // athlete's 12, as games have it: steering comes first
    float turnGain    = 6.0f;     // how hard the character steers at the input
    float turnGainRun = 10.0f;
    float turnRateStand = 4.6f;   // max rad/s at a standstill - steps, not a turret
    float turnRateDash  = 6.4f;   // the same with a run to come out of it
    float turnRateWalk  = 3.10f;  // max rad/s at a walk - the gait can still plant this
    float turnRateJog   = 5.4f;   // a runner turns on every plant, and in the air between
    float turnRateRun   = 4.2f;   // max rad/s at full speed
    float turnAccel     = 11.0f;  // how quickly the turn rate itself changes
    float turnAccelRun  = 20.0f;
    float turnSlowdown  = 0.55f;  // speed multiplier during the sharpest turns
    float turnBrakeRun  = 0.42f;  // the same for a runner, who brakes into a hairpin
};

class Character {
public:
    void init(const Vec3& pos, float yaw);

    // The body being moved. Nothing in the controller is "a person walks at
    // 1.45 m/s" any more - those numbers are the reference body, and this
    // takes them to whoever is actually walking: a long leg swings further per
    // step, and acceleration is force over mass. Call it right after init()
    // and before any per-person variation. It multiplies the reference
    // numbers; a second call starts from the same snapshot, so a reset
    // cannot stack the scale on itself.
    void applyPhysique(const Physique& p);
    const Physique& physique() const { return m_phys; }
    float mass() const { return m_phys.mass; }

    // moveDir: desired world-space direction (unit or zero).
    // gait: 0 = walk, 1 = jog, 2 = sprint
    void update(const Vec3& moveDir, int gait, float dt);
    void setCrouch(bool held) { m_crouchHeld = held; }

    // Ground grip, 1 = dry. The weather module feeds this in: on ice the
    // character accelerates, brakes and turns far less willingly.
    void setTraction(float t) { m_traction = clampf(t, 0.2f, 1.0f); }
    // Weather and the ground, times what is still on the soles. A soaked
    // walk is not ice, but it is not dry rubber either.
    float traction() const { return soleGrip(); }

    // Water in the clothes and on the shoes, 0 = dry. The sea writes this
    // while the body is in it; on land it dries with the wind. The gait
    // never sees a number - it feels it as grip.
    void soak(float w) { m_wet = std::max(m_wet, saturate(w)); }
    float wet() const { return m_wet; }

    // The world is not a single plane any more: the sea bed slopes away from
    // the beach. Height is where the feet belong; the normal is which way the
    // ground faces. Without the normal, gravity has no downhill and a walk
    // up the beach is the same work as a walk on the yard.
    void setGroundHeight(float y) { m_groundY = y; }
    float groundHeight() const { return m_groundY; }

    // How far the sole is below the hard height field. Sand, mud, a
    // puddle: GroundFeel::sink already had the metres; the body used
    // to hover on the crust and only the pose crouched. Floating (a
    // swim, a hop) ignores it - the medium is not the dirt.
    void setSink(float s) { m_sink = clampf(s, 0.0f, 0.20f); }
    float sink() const { return m_sink; }
    void setGroundNormal(const Vec3& n);
    const Vec3& groundNormal() const { return m_groundN; }

    // Downhill speed the feet did not ask for. Ice on a beach: you wanted
    // to stop and the ground did not let you. Whoever owns balance reads
    // this the same way they read a snag.
    float slideExcess() const { return m_slideExcess; }

    // Air moving past the body, m/s. Same vector Weather::windAt already
    // hands cloth and bullets: relative, so a sprint downwind is almost
    // still air and a walk into a gale is standing in a faster one.
    void setWind(const Vec3& airVel) { m_wind = Vec3(airVel.x, 0.0f, airVel.z); }
    const Vec3& wind() const { return m_wind; }

    // The medium the body is moving through, 1 = air. Water halves the top
    // speed, takes most of the acceleration away and makes a turn a slow thing:
    // you cannot sprint or pivot in chest deep water. Nothing here knows what
    // water IS - it is three multipliers, and the water engine sets them.
    void setMedium(float speedScale, float accelScale, float turnScale) {
        m_mediumSpeed = clampf(speedScale, 0.05f, 1.0f);
        m_mediumAccel = clampf(accelScale, 0.05f, 1.0f);
        m_mediumTurn  = clampf(turnScale,  0.05f, 2.0f);
    }

    // Standing water in the street, mm where the feet are. Millimetres are
    // nothing; past a shoe's sole every step has to be pulled out of it, and a
    // runner pays about twice what a walker does. 0 = exactly as before.
    void setWade(float mm) { m_wadeMM = clampf(mm, 0.0f, 120.0f); }
    float wade() const { return m_wade; }           // 0..1, eased: how deep it feels

    // While the body is swimming the controller no longer owns its height: the
    // water does, through buoyancy. It keeps steering the XZ and writes the
    // height it is given, exactly as it writes the ground height on land.
    void setFloating(bool on, float y) { m_floating = on; m_floatY = y; }
    bool floating() const { return m_floating; }

    // Vertical speed while something else owns Y (a hop, a fall). The
    // swimmer reads it the frame the feet meet the surface, so a dive
    // off a pier arrives with the speed it actually had, not zero.
    void setLiftVel(float vy) { m_liftVel = vy; }
    float liftVel() const { return m_liftVel; }

    // While aiming the body faces the camera instead of the movement direction,
    // and the velocity is allowed to leave the facing - that is what makes
    // strafing possible without breaking the momentum model.
    void setAimLock(bool on, float yaw) { m_aimLock = on; m_aimYaw = yaw; }
    bool aimLock() const { return m_aimLock; }

    // Off its feet. While this is set the controller stops steering entirely:
    // a body on the ground is driven by the knockdown solver (anim/Knockdown),
    // which slides it and writes the result back through teleport(). Without
    // this the controller would keep trying to walk the body somewhere while
    // it is lying on its back.
    void setDown(bool down);
    bool down() const { return m_down; }

    // Collision response. `delta` is the separation to apply, `normal` points
    // out of the contact: the velocity driving into it is cancelled so the body
    // slides along the surface instead of grinding into it.
    //
    // Returns how much inward speed was cancelled, m/s. A glance is near
    // zero; a sprint into a wall is several metres a second. Whoever wants
    // a stagger from that contact reads this and hands it to Knockdown::hit.
    float pushOut(const Vec3& delta, const Vec3& normal);
    // The same against something that is itself moving - a bumper, a door
    // swinging shut. Only the speed INTO it relative to its own motion is
    // taken out, so a creeping car walks the body back at its own pace
    // instead of the body standing its ground inside the bonnet. Returns
    // the relative speed cancelled, m/s.
    float pushOut(const Vec3& delta, const Vec3& normal, const Vec3& surfaceVel);
    void addImpulse(const Vec3& v);
    void teleport(const Vec3& p) { m_st.pos = Vec3(p.x, bodyY(), p.z); }
    void setYaw(float yaw) { m_st.yaw = wrapPi(yaw); }

    // The knockdown solver (and anything else that is carrying the body)
    // publishes the motion it is applying so the rest of the world can see
    // it. Without this a sliding body reports zero speed: the crowd will not
    // bowl, the traffic will not brake, wildlife will not flush.
    void setVelocity(const Vec3& v);

    // How spent the legs are. Sprinting is work, and the same muscles plant
    // a recovery step, so a body that has been running is easier to put down.
    // 0 = fresh, 1 = empty.
    float effort() const { return m_effort; }
    bool  winded() const { return m_winded; }
    int   gaitUsed() const { return m_gaitUsed; }

    // Extra tiredness from being hurt, 0 = fresh, 1 = spent. Folded into the
    // same cap as sprint effort so a beaten body cannot just run away at 6 m/s.
    void setStrain(float s) { m_strain = saturate(s); }
    float strain() const { return m_strain; }

    // What a wound takes off the stride. 1 = fresh. Folded into the gait
    // speed, not into strain: strain is tired, this is a leg that will
    // not push.
    void setHurtScale(float s) { m_hurtScale = clampf(s, 0.18f, 1.0f); }
    float hurtScale() const { return m_hurtScale; }

    // What a cold or cooked core takes off the stride. Same door as a
    // hurt leg: BodyHeat::staminaMul() is watts, this is the walk those
    // watts buy. Strain only caps a sprint; heat slows every gait.
    void setHeatScale(float s) { m_heatScale = clampf(s, 0.18f, 1.0f); }
    float heatScale() const { return m_heatScale; }
    // How long the breath lasts, 1 = ordinary: FitLife::breath().
    void setStamina(float s) { m_stamina = clampf(s, 0.4f, 1.8f); }

    // Hard ceiling on the gait this frame. A punch, a guard, a crouch: the
    // caller already knows the body is busy, and this is how it tells the
    // legs. 0 walk, 1 jog, 2 sprint.
    void setGaitCap(int g) { m_gaitCap = (g <= 0) ? 0 : (g >= 2 ? 2 : 1); }
    int  gaitCap() const { return m_gaitCap; }

    // A landing the feet caught. `impactVy` is speed into the plane,
    // positive down. Until the plants have taken it the gait stays
    // short and the shove is lazy - that is the stumble you see after
    // a hop, not a trip.
    void absorbLand(float impactVy);
    float recover() const { return m_recover; }

    const CharacterState& state() const { return m_st; }
    MoveConfig config;

private:
    // Where the feet belong this frame: the sea bed, or wherever the water has
    // floated the body to.
    float bodyY() const { return m_floating ? m_floatY : m_groundY - m_sink; }
    float soleGrip() const {
        return clampf(m_traction * lerpf(1.0f, 0.40f, m_wet), 0.14f, 1.0f);
    }

    void publishSpeed();

    CharacterState m_st;
    Physique m_phys;
    Vec3  m_prevVel;
    float m_targetSpeedSmoothed = 0.0f;
    float m_traction = 1.0f;
    float m_wet = 0.0f;
    bool  m_down = false;
    bool  m_crouchHeld = false;
    float m_crouchDrive = 0;
    bool  m_aimLock = false;
    float m_aimYaw = 0.0f;
    float m_groundY = 0.0f;
    float m_sink = 0.0f;
    Vec3  m_groundN = Vec3(0, 1, 0);
    float m_slideExcess = 0.0f;
    Vec3  m_wind;
    float m_floatY = 0.0f;
    bool  m_floating = false;
    float m_liftVel = 0.0f;
    float m_mediumSpeed = 1.0f, m_mediumAccel = 1.0f, m_mediumTurn = 1.0f;
    float m_wadeMM = 0.0f, m_wade = 0.0f;

    // applyPhysique multiplies the reference numbers. Capture them once so a
    // second call (a reset, a body swap) does not stack the scale on itself.
    MoveConfig m_baseConfig;
    bool  m_haveBase = false;

    float m_effort = 0.0f;
    float m_panting = 0.0f;     // seconds before a winded runner starts to recover on the move
    float m_strain = 0.0f;
    float m_hurtScale = 1.0f;
    float m_heatScale = 1.0f;
    float m_stamina = 1.0f;
    bool  m_winded = false;
    int   m_gaitUsed = 1;
    int   m_gaitCap = 2;
    float m_recover = 0.0f;
};

} // namespace pm
