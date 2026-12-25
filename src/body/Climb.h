// =============================================================================
//  Climb.h - a wall that is too high to vault.
//
//  Vault stops at 0.78 of a body's height: over that a hand on the lip and a
//  swing of the hips is not enough. What is left is what people really do. Run
//  up, one foot against the wall, both hands over the lip; hang there while
//  the body swings and settles; go along the lip hand after hand; pull up,
//  get the chest over, press, a knee over the top and stand. Or let go. And
//  the same thing backwards: turn round at an edge, a leg down, and hang.
//
//  The hands are the fixed points. Everything else follows from them: where
//  the shoulders can be (the arm's own length), where the hips can be (the
//  trunk's), where on the wall the feet find a hold. So a short person hangs
//  higher on the same wall and has to jump for a lip a tall one just takes.
//
//  How high is "too high" is not one number either. 1.35 of stature is the
//  most anybody gets, and under it the lip has to be within the arms' reach
//  from the top of THIS body's jump: a limp, tired arms or a heavy body lower
//  it. How long the hands last is counted the same way.
//
//  Works on the boxes findVault works on, and asks in the same words:
//
//      LedgeOffer o = findLedge(feet, yaw, groundY, speed, body, world);
//      if (o.ok) climb.begin(o, pose, velocity);
//      ...
//      climb.update(dt, input, pose);          // writes the whole pose
//      if (climb.consumeFinished()) switch (climb.end()) { ... }
//
//  Units: metres, seconds, radians, left-handed, Y up, left is -X.
// =============================================================================
#pragma once
#include "Dive.h"

namespace pm {

// What the arms and legs are good for today. 1 = sound, 0 = useless.
struct ClimbFitness {
    float arm[2] = { 1, 1 };
    float leg[2] = { 1, 1 };
    float strain = 0.0f;             // 0 fresh .. 1 spent
};

struct ClimbConfig {
    float reach         = 1.00f;     // feet to the wall from a stand, of a 1.79 m body
    float reachPerSpeed = 0.24f;     // ... and this many seconds of a run-up more
    float minAlign      = 0.55f;     // facing must point into the face
    float minHeightFrac = 0.50f;     // under this it is a step or a vault
    float maxHeightFrac = 1.35f;     // over this nobody
    float hold          = 28.0f;     // s a fresh, average body can hang
    bool  steady        = false;     // never lets go by himself and always gets up, only slower: the player
    float pullTime      = 1.46f;     // s from the hang to standing on top
    float lowerTime     = 1.78f;     // s from standing on top to the hang
    float shimmyStep    = 0.28f;     // m a hand travels, of a 1.79 m body
    float shimmyTime    = 0.25f;     // s it takes
};

struct LedgeOffer {
    bool  ok = false;
    bool  lower = false;             // from the top down, not from the ground up
    int   box = -1;
    Vec3  lip;                       // on the edge, in front of the body
    Vec3  normal;                    // out of the wall, flat, unit
    float height = 0.0f;             // lip above the ground at its foot
    float dist = 99.0f;              // feet to the wall
    float left = 0.0f, right = 0.0f; // how far the edge goes on, as the climber sees it
    float depth = 0.0f;              // of the top, away from the edge
    float below = 99.0f;             // how far the wall itself goes down under the lip
    bool  top = true;                // there is room to stand up on it
};

// The nearest lip this body can get its hands on. `speed` is how fast it is
// already moving towards the wall.
LedgeOffer findLedge(const Vec3& feet, float yaw, float groundY, float speed,
                     const HumanRig& rig, const Physique& phys, const AcroWorld& w,
                     const ClimbFitness& fit = ClimbFitness(), const ClimbConfig& cfg = ClimbConfig());

// Standing on something near its edge: the edge to go down over.
LedgeOffer findLowering(const Vec3& feet, float yaw, float groundY,
                        const HumanRig& rig, const AcroWorld& w, const ClimbConfig& cfg = ClimbConfig());

enum class ClimbStage : uint8_t { None, Leap, Hang, Pull, Turn, Lower };
enum class ClimbEnd : uint8_t {
    None,
    Top,             // standing on it: the gait goes on, velocity() is a step
    LetGo,           // on purpose: fall from here, velocity() is the push off
    Slipped          // the hands gave out: the body belongs to the physics
};
const char* climbStageName(ClimbStage s);
const char* climbEndName(ClimbEnd e);

struct ClimbInput {
    float along = 0.0f;              // -1 left .. +1 right along the lip
    bool  up = false;                // pull up as soon as the hands are on
    bool  drop = false;              // let go
};

class Climb {
public:
    void init(const HumanRig* rig, const Physique& phys);
    void reset();
    void setFitness(const ClimbFitness& f) { m_fit = f; }

    // `pose` is the body as it is now (world transforms valid), `vel` how it moves.
    bool begin(const LedgeOffer& o, const Pose& pose, const Vec3& vel);
    void update(float dt, const ClimbInput& in, Pose& out);
    // The wall moved: the climb goes with it.
    void carry(const Vec3& d) { m_offer.lip += d; m_drift += d; }
    // Somebody else takes the body (a hit, a blast).
    void cancel() { m_stage = ClimbStage::None; }

    bool       active() const { return m_stage != ClimbStage::None; }
    ClimbStage stage() const { return m_stage; }
    ClimbEnd   end() const { return m_end; }
    bool       consumeFinished() { const bool f = m_finished; m_finished = false; return f; }
    const LedgeOffer& offer() const { return m_offer; }

    Vec3  feet() const;              // for the controller: under the hips
    float yaw() const { return m_yaw; }
    Vec3  velocity() const { return m_vel; }
    int   lastFoot() const { return 1 - m_lead; }      // the one that comes down last on the top
    void  jolt(const Vec3& vel);     // a blow he holds on through: the body swings from it
    float holdLeft() const { return m_hold; }          // s before the hands go
    bool  canPull() const;
    // Where a hand holds the lip, and whether it does.
    Vec3  grip(int side) const { return world(Vec3(m_hand[side], 0, 0)); }
    bool  gripping(int side) const;
    // 1 the fingers are hooked over the edge .. 0 the palm lies on the top.
    float hooked(int side) const { return 1.0f - regrip(side, m_stage == ClimbStage::Leap ? m_s0 : m_s); }

    ClimbConfig cfg;

    // Lengths of this body the climb is made of.
    struct Sizes {
        float k = 1, ka = 1, kl = 1, kf = 1;           // trunk, arm, leg, foot
        float reach = 0.55f;                           // shoulder to wrist
        float up = 0.5f;                               // hips to shoulders
        float wide = 0.19f;                            // shoulder off the midline
        float hip = 0.93f;                             // hips above the soles, standing
        float ankle = 0.08f;
        float stand = 0.14f, stagger = 0.063f;         // the gait's stand: a foot off the midline, the right one ahead and the left behind
        Vec3  ball;                                    // ankle to the ground under the ball of the foot
        Vec3  toe;                                     // ankle to the joint of the toes
        void from(const HumanRig& rig);
    };

private:
    // One instant of a climb, in the frame of the lip: x to the climber's
    // right, y up from the lip, z out from the wall.
    struct Frame {
        Vec3  hip;
        float pitch = 0, curl = 0, roll = 0, turn = 0, look = 0, glance = 0;
        Vec3  hand[2];               // the point of the lip under the palm
        float tilt[2] = { 0, 0 };    // of the hand over the edge, radians
        float handIn[2] = { 0, 0 };  // how far the wrist is past the edge
        float handW[2] = { 1, 1 };
        Vec3  wrist[2];              // a hand on its way there,
        float air[2] = { 0, 0 };     // and how much of it still is
        float armUp[2] = { 0, 0 }, armBend[2] = { 0.3f, 0.3f };   // a free arm
        float press = 0;             // elbows over the hands (0) .. behind them (1)
        float elbowUp[2] = { 0, 0 }; // 0 elbows down (pulling) .. 1 out (pressing)
        Vec3  foot[2];               // ankle
        float footTurn[2] = { 0, 0 };
        float toe[2] = { 0, 0 };     // 0 flat .. 1 toes up against the wall
        float footW[2] = { 1, 1 };
        float knee[2] = { 0, 0 };    // 0 to the side (against a wall) .. 1 ahead
        float thigh[2] = { 0.2f, 0.2f }, calf[2] = { 0.3f, 0.3f };   // a free leg
    };

    Vec3  world(const Vec3& f) const { return m_offer.lip + m_right * f.x + Vec3(0, f.y, 0) + m_offer.normal * f.z; }
    Vec3  local(const Vec3& q) const {
        const Vec3 d = q - m_offer.lip;
        return Vec3(dot(d, m_right), d.y, dot(d, m_offer.normal));
    }
    Vec3  wristAt(const Vec3& hold, float tilt, float in) const;
    Frame pathAt(float s) const;                       // hang (0) .. standing (1)
    float hipYAt(float s) const;
    float wallOut() const;
    float regrip(int side, float s) const;
    void  build(const Frame& f, Pose& p) const;
    float ease(float s) const;
    void  clearJoints(Pose& p, float arms) const;
    void  aboveGround(Pose& p) const;
    void  letGoOfWall(Frame& f) const;
    float legOnWall(int side, float t) const;

    void  leap(float dt, const ClimbInput& in, Pose& out);
    void  hang(float dt, const ClimbInput& in);
    void  swing(float dt);
    void  footwork(float dt);
    void  finish(ClimbEnd e);
    bool  braced(float y) const { return -y < m_offer.below - 0.05f; }
    bool  legsHang() const;             // the wall ends above where the feet would be

    const HumanRig* m_rig = nullptr;
    Physique     m_phys;
    ClimbFitness m_fit;
    Sizes        m_z;
    BodyBalls    m_shape;
    LedgeOffer   m_offer;
    Vec3         m_right;
    Vec3         m_drift;
    float        m_yaw = 0.0f;
    ClimbStage   m_stage = ClimbStage::None;
    ClimbEnd     m_end = ClimbEnd::None;
    bool         m_finished = false;
    float        m_t = 0.0f;
    float        m_hold = 0.0f;
    Vec3         m_vel, m_hipWas;
    bool         m_haveHip = false;
    float        m_hipHang = -1.0f;                    // hips under the lip, hanging still
    float        m_inTop = 1.0f;                       // how far in onto the top one stands
    int          m_lead = 1;                           // the leg that goes over first

    // --- the leap ---
    Pose  m_from;
    mutable Pose m_work;
    Vec3  m_hip0, m_v0, m_hip1;
    float m_tDip = 0, m_tOff = 0, m_tCatch = 0, m_dip = 0, m_vyOff = 0, m_yOff = 0, m_vz1 = 0, m_tBrake = 0;
    bool  m_flat = false;                              // the hands come down on the top, not over the edge
    float m_s0 = 0.0f;                                 // where on the way up the hands arrive
    Vec3  m_plant[2];
    float m_footYaw[2] = { 0, 0 };     // of a foot on the ground, before it turns
    bool  m_planted[2] = { true, true };
    float m_yaw0 = 0.0f;
    acro::LimbSet m_legFree[2];
    float m_legT = -1.0f;                              // legs still on their way to the wall

    // --- the hang ---
    float m_mid = 0.0f, m_midV = 0.0f;                 // body along the lip
    float m_out = 0, m_outV = 0, m_sag = 0, m_sagV = 0, m_side = 0, m_sideV = 0;
    float m_hand[2] = { 0, 0 };
    float m_half = 0.24f;                              // of the spread between them
    float m_handLift[2] = { 0, 0 };
    float m_foot[2] = { 0, 0 };
    float m_footLift[2] = { 0, 0 };
    int   m_step = 0;                                  // 0 still, 1 leading hand, 2 the other
    int   m_stepSide = 0;
    float m_stepT = 0, m_stepFrom = 0, m_stepTo = 0;
    int   m_footSide = -1;
    float m_footT = 0, m_footFrom = 0, m_footTo = 0;
    float m_glance = 0.0f;
    bool  m_wantUp = false;

    // --- up and down ---
    float m_s = 0.0f, m_rate = 0.0f;
    float m_try = -1.0f;                               // a pull that will not make it
};

} // namespace pm
