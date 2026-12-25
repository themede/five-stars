// =============================================================================
//  AirBody.h - a jump, a drop and what the landing makes of them, in the game.
//
//  The whole of a jump as a body does it: down before it goes up, off
//  the feet, through the air with something to land on, and what the landing
//  makes of it. HeroMotion keeps the seams and the stride; this writes the pose.
//
//      on the ground  ground()   the crouch before a jump, the knees after one
//      in the air     air()      over HeroMotion::air, before its finish(Air)
//      at the touch   choose()   what the landing is; begin() for Roll and Hands
//      owns()         update()   the body is on a path: feet(), yaw(), velocity()
//
//  By the speed into the ground (JumpConfig-free, m/s) and along it:
//      Knees   the legs take it, deeper the harder, and he goes on;
//      Roll    too much for that and there is a run to turn it into;
//      Hands   too much and no run: down on hands and knees, and up again;
//      Fall    nobody lands that. The caller has a fall for it.
// =============================================================================
#pragma once
#include "Dive.h"
#include "../game/Character.h"
#include "../game/Jumper.h"

namespace pm {

enum class AirLanding : uint8_t { Knees, Roll, Hands, Fall };
const char* airLandingName(AirLanding k);

struct AirConfig {
    float knees = 1.20f;       // of his height: a drop the legs take
    float down  = 2.50f;       // ... and one he is still in control after, rolling or on his hands
    float run   = 2.20f;       // m/s along the ground a roll needs
    float keep  = 0.88f;       // share of the run left after the roll
    float windup = 0.16f;      // s of crouch before a jump from a stand (JumpConfig::windup)
};

class AirBody {
public:
    void init(HumanRig* rig, const Physique& phys);
    void reset();
    void setHeightQuery(float (*fn)(void*, float, float), void* user) { m_fn = fn; m_user = user; }
    // Boxes a roll must not go through.
    void setBoxes(const VaultBox* b, int n) { m_boxes = b; m_count = n; }

    // Over the finished gait, before HeroMotion::finish(Gait).
    void ground(const JumpState& hop, const CharacterState& cs, float dt, Pose& pose);
    // What HeroMotion::finish should hear of the wind-up: its dip lets go half way.
    static float dip(const JumpState& hop) { return hop.windup < 0.45f ? hop.windup : 0.0f; }
    // `lead` is the foot that lands first (HeroMotion::lead), `arms` 0..1 how much
    // the arms are free (a drawn weapon keeps them).
    void air(const JumpState& hop, const CharacterState& cs, int lead, float arms, float dt, Pose& pose);

    // He falls from a height and from nothing else: a bad leg only brings the roll or
    // the hands sooner, ice makes him slip (below).
    AirLanding choose(float down, float along, float limp) const;
    // The ground or a leg went from under him at the touch, 0..1: he catches it. The
    // arms go out and the hips sway while he walks on; the stick stays his.
    void slip(float how) { m_slip = saturate(how); m_slipT = 0.0f; }
    // `pose` is the last one drawn. False: no room for it, it is a fall.
    bool begin(AirLanding kind, const CharacterState& cs, float down, const Pose& pose);
    // A dive the player asked for, over in a roll (docs/body/air.md).
    bool dive(const CharacterState& cs, const Vec3& way, const Pose& pose);
    // What of the harm a landing on straight legs would do is left: a roll spends it on the way.
    static float hurt(AirLanding k) { return k == AirLanding::Roll ? 0.25f : k == AirLanding::Hands ? 0.7f : 1.0f; }
    // What a fall from high up throws him forward with, m/s.
    static Vec3 fallPush(const CharacterState& cs, float down) {
        return Vec3(std::sin(cs.yaw), 0.0f, std::cos(cs.yaw)) * std::min(0.45f * down, 5.0f);
    }
    bool owns() const { return m_own != Own::None; }
    bool rolling() const { return m_own == Own::Roll; }
    // `hurry`: he is asked to move. He gets off his hands sooner, not at once.
    void update(float dt, Pose& pose, bool hurry = false);
    bool consumeFinished() { const bool f = m_done; m_done = false; return f; }
    Vec3  feet() const { return m_feet; }
    float yaw() const { return m_yaw; }
    Vec3  velocity() const { return m_vel; }
    int   lead() const { return m_side; }
    // The roll met a wall: out of it, and how fast he was.
    bool  hitWall(Vec3& normal, float& into) const;
    void  cancel() { m_own = Own::None; m_done = false; m_roll.reset(); }

    AirConfig cfg;

private:
    // One way of holding a body, radians. 0 = left, 1 = right.
    struct Hold {
        float lean = 0, bend = 0, twist = 0, nod = 0;
        float hip[2] = {}, knee[2] = {}, splay[2] = {}, toe[2] = {};
        float raise[2] = {}, spread[2] = {}, elbow[2] = {};
    };
    enum { kHold = sizeof(Hold) / sizeof(float) };
    static Hold mix(const Hold& a, const Hold& b, float w);
    void write(const Hold& h, const Vec3& pos, float yaw, float hips, Pose& pose, bool arms) const;
    float height(float x, float z, float other) const { return m_fn ? m_fn(m_user, x, z) : other; }
    AcroWorld world() const;
    void hands(float dt, Pose& pose);
    // Speed into the ground after a drop of so many of his heights, m/s.
    float speedOf(float heights) const { return std::sqrt(2.0f * 9.81f * heights * m_phys.height); }

    enum class Own : uint8_t { None, Roll, Hands };
    HumanRig* m_rig = nullptr;
    Physique  m_phys;
    float (*m_fn)(void*, float, float) = nullptr;
    void*     m_user = nullptr;
    const VaultBox* m_boxes = nullptr;
    int       m_count = 0;

    float   m_slip = 0.0f, m_slipT = 9.0f;
    float   m_rush = 0.0f;                // 0..1 of the hurry off his hands

    // the flight
    bool    m_up = false;
    float   m_t = 0.0f, m_run = 0.0f, m_whole = 0.0f, m_wheel = 0.0f;
    Spring1 m_liftCh[2];
    float   m_lift[2] = {};               // how far a foot is held up over an edge, m
    Spring1 m_ch[kHold];
    Spring1 m_hips;
    // the knees after a landing
    float   m_landT = 9.0f, m_landV = 0.0f, m_landRun = 0.0f;
    bool    m_wasUp = false;
    float   m_vy = 0.0f;
    // a landing on a path
    Own      m_own = Own::None;
    bool     m_done = false;
    RollPath m_roll;
    int      m_side = 1;
    float    m_age = 0.0f, m_yaw = 0.0f, m_hard = 0.0f;
    Vec3     m_at, m_feet, m_vel;
    float    m_slide = 0.0f;
};

} // namespace pm
