// =============================================================================
//  Dive.h - throwing yourself at the ground on purpose, and rolling out of it.
//
//  A roll is written here the way the engine writes every deliberate move: as
//  a PATH, not as a clip. What is scripted is how far round the trunk has
//  turned, how tightly it is curled and where the limbs want to be. What is
//  NOT scripted is how high the body is: that comes from the body's own
//  outside (BodyBalls), laid on whatever ground is under it. So the trunk is
//  on the ground at every angle by construction, at any height of person, on a
//  slope and over a kerb, and it can neither float nor sink.
//
//  Three more things follow from geometry rather than from keys:
//
//    * The head stays clear. The trunk is banked towards one shoulder and
//      turned across the way it travels, so the line of contact runs palm,
//      shoulder, across the back, opposite hip - and passes beside the head.
//    * The body travels by its centre of mass: a ballistic arc while nothing
//      touches, a steady (and slowly shed) speed while it rolls.
//    * Backwards, sideways and forwards are one roll. The trunk always turns
//      over the heading; only the way the body faces in that frame differs.
//
//  Who uses it:
//      Dive          the player's dive: run, stand, crouch, eight ways, and
//                    the flat one that stays down;
//      AirReact      a landing from height with speed (RollEntry::Feet);
//      BailOut       the same, out of a car.
//
//  When the path meets something it was not laid for - a wall, a drop - it
//  stops being a path: end() says HitWall or OffLedge, the velocity is left in
//  velocity(), and the physics takes the body from the pose it is in.
//
//  Units: metres, seconds, radians, left-handed, Y up, left is -X.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "BodyTypes.h"
#include "../anim/Vault.h"           // VaultBox: the boxes the game already hands out

namespace pm {

// ---------------------------------------------------------------------------
//  The world as a move on purpose sees it: a height under a point and boxes.
//  Any of the three may be missing. `solid` is asked as well when it is given.
// ---------------------------------------------------------------------------
struct AcroWorld {
    float groundY = 0.0f;
    float (*heightFn)(void* user, float x, float z) = nullptr;
    void* heightUser = nullptr;
    const VaultBox* boxes = nullptr;
    int   count = 0;
    const StaticWorld* solid = nullptr;

    float height(float x, float z) const;
    // The highest thing to stand on at (x, z) that is not above `under`.
    float floorAt(float x, float z, float under) const;
    Vec3  normalAt(float x, float z, float under) const;
    // Distance along `dir` (flat, unit) from `p` to a face that stands in the
    // way of a body between heights y0 and y1; `far` if there is none.
    float wallAhead(const Vec3& p, const Vec3& dir, float y0, float y1, float far,
                    Vec3* normal = nullptr, int* box = nullptr) const;
};

// ---------------------------------------------------------------------------
//  The outside of a body: balls on its bones, sized from the character mesh.
// ---------------------------------------------------------------------------
struct BodyBall {
    int   bone = 0;
    Vec3  at;                        // in the bone's frame, metres
    float r = 0.1f;
    Part  part = Part::Pelvis;
    bool  trunk = false;             // may carry the body in a roll
};

class BodyBalls {
public:
    void build(const HumanRig& rig);
    const std::vector<BodyBall>& balls() const { return m_balls; }
    Vec3 centre(const Pose& p, const BodyBall& b) const {
        return p.worldPos[(size_t)b.bone] + rotate(p.worldRot[(size_t)b.bone], b.at);
    }
    // How far the lowest ball of the chosen kind is above the ground (negative
    // = in it). `under` caps what counts as ground, so a roof is not one.
    float gap(const Pose& p, const AcroWorld& w, bool trunkOnly, int* which = nullptr) const;
    // The gap of one part.
    float partGap(const Pose& p, const AcroWorld& w, Part part) const;

private:
    std::vector<BodyBall> m_balls;
};

// ---------------------------------------------------------------------------
//  Small tools the moves share.
// ---------------------------------------------------------------------------
namespace acro {
Vec3 yawFwd(float yaw);
Vec3 yawRight(float yaw);
// Centre of mass of a pose (world transforms valid), from the sixteen parts.
Vec3 comOf(const HumanRig& rig, const Pose& p);
// a -> b by w: the pelvis in world space, everything else as local rotations.
// The two may keep the pelvis on different bones (the gait puts the root on
// the ground, a path puts it in the hips); the result has it on the root.
void blend(const HumanRig& rig, const Pose& a, const Pose& b, float w, Pose& out);
// Moves a whole pose without touching its shape.
void shift(Pose& p, const HumanRig& rig, const Vec3& d);
// Ankle and wrist to a world point. `pole` is where the knee or elbow goes.
void leg(const HumanRig& rig, Pose& p, int side, const Vec3& ankle, const Vec3& pole, float w = 1.0f);
void arm(const HumanRig& rig, Pose& p, int side, const Vec3& wrist, const Vec3& pole, float w = 1.0f);
void footRot(const HumanRig& rig, Pose& p, int side, const Quat& world, float w = 1.0f);
void handRot(const HumanRig& rig, Pose& p, int side, const Quat& world, float w = 1.0f);
// A palm on a surface: fingers along `fingers`, palm into -normal.
Quat palmOn(int side, const Vec3& fingers, const Vec3& normal);
// Recomputes the world transforms of everything hanging off the bones.
void refresh(const HumanRig& rig, Pose& p);

// One way of holding a limb: upper bone, lower bone, hand or foot, as local
// rotations. Going from one place to another through the middle of the joint
// is how elbows and knees flip; turning from one posture into another cannot.
// So a limb that changes what it is doing is solved for both and mixed.
struct LimbSet { Quat up, fore, end; };
LimbSet armSet(const HumanRig& rig, const Pose& p, int side);
Quat wristWithin(int side, const Quat& local);       // the hand in the forearm, what a wrist can do of it
Quat ankleWithin(const Quat& local);                 // the same for a foot
LimbSet legSet(const HumanRig& rig, const Pose& p, int side);
LimbSet mix(const LimbSet& a, const LimbSet& b, float w);
void setArm(const HumanRig& rig, Pose& p, int side, const LimbSet& s);
void setLeg(const HumanRig& rig, Pose& p, int side, const LimbSet& s);
// The end of a limb moved a little, the elbow or knee left in the plane it is
// in; the bones keep their own roll.
void nudgeArm(const HumanRig& rig, Pose& p, int side, const Vec3& wrist);
void nudgeLeg(const HumanRig& rig, Pose& p, int side, const Vec3& ankle);

// The value at t of a curve through n keys: no overshoot, no corner, level at
// both ends.
float track(const float* at, const float* v, int n, float t);
// Cubic between two states: value and speed at both ends, T seconds apart.
float hermite(float a, float va, float b, float vb, float T, float t);
float hermiteVel(float a, float va, float b, float vb, float T, float t);
} // namespace acro

// Takes the step out of a change of owner: remembers the last pose a move
// wrote and lets go of it over a fraction of a second, under whatever writes
// the pose from then on (the gait, usually).
class PoseHandover {
public:
    // `vel` is how fast the body was moving in that pose, so the pose that is
    // let go of travels along with the one that takes over.
    void begin(const HumanRig& rig, const Pose& last, const Vec3& vel, float seconds = 0.22f);
    bool active() const { return m_t < m_len; }
    void reset() { m_t = m_len = 0.0f; }
    void apply(float dt, Pose& pose);

private:
    const HumanRig* m_rig = nullptr;
    Pose  m_from, m_mix;
    Vec3  m_vel;
    float m_t = 0.0f, m_len = 0.0f;
};

// ---------------------------------------------------------------------------
//  The roll.
// ---------------------------------------------------------------------------
enum class RollEntry : uint8_t {
    Hands,       // a dive: a flight, the palms first
    Feet,        // a landing: the feet take the first of it, then over
    Back         // backwards: sit, over a shoulder, hands, feet
};

enum class RollEnd : uint8_t {
    None,        // still going
    Running,     // on the feet, moving: the gait takes over
    Crouched,    // on the feet, slow or asked to stay low
    Prone,       // flat on the front, on purpose
    HitWall,     // something was in the way: a real fall from here
    OffLedge     // the ground was not there: a real flight from here
};
const char* rollEndName(RollEnd e);

enum class RollPhase : uint8_t { None, Push, Flight, Hands, Roll, Rise, Slide };
const char* rollPhaseName(RollPhase p);

struct RollStart {
    RollEntry   entry = RollEntry::Hands;
    const Pose* from = nullptr;      // the pose now (world transforms valid)
    Vec3  comVel;                    // m/s; for Feet with the fall still in it
    float yaw = 0.0f;                // where the body faces
    float heading = 0.0f;            // where it is going, world yaw
    int   shoulder = -1;             // 0 left, 1 right, -1 = the easy one
    float pushSpeed = 0.0f;          // flat speed at take-off; 0 = keep comVel's
    float keep = 0.68f;              // share of the flat speed left at the end
    float endYaw = 0.0f;             // the facing to come up in ...
    bool  useEndYaw = false;         // ... when it is not the heading
    bool  prone = false;             // stay down on the front (Hands only)
    bool  low = false;               // come up into a crouch
    bool  drawn = false;             // nothing physical follows the path, it is what the eye sees:
                                     // legs with weight, no step in front, palms and knees kept tighter
    float vigour = 1.0f;             // 1 fresh .. 0.6 spent: slower off the ground
};

class RollPath {
public:
    void init(const HumanRig* rig, const Physique& phys);
    bool begin(const RollStart& s, const AcroWorld& w);
    void reset();
    // Advances the path and writes a whole pose (world transforms valid). On
    // the frame it ends it still writes the last pose.
    void update(float dt, const AcroWorld& w, Pose& out);

    bool      active() const { return m_phase != RollPhase::None; }
    RollPhase phase()  const { return m_phase; }
    RollEnd   end()    const { return m_end; }
    bool      consumeFinished() { const bool f = m_finished; m_finished = false; return f; }
    float     time()   const { return m_t; }
    float     total()  const { return m_T[kEvents - 1]; }
    float     u()      const { return total() > 0.0f ? saturate(m_t / total()) : 0.0f; }
    Vec3      velocity() const { return m_vel; }    // of the centre of mass
    Vec3      com()    const { return m_com; }
    float     yaw()    const { return m_yawOut; }   // the facing a controller should have
    Vec3      feet()   const { return m_feet; }     // ground point for a controller
    int       shoulder() const { return m_side; }
    // The wall it ran into, when end() == HitWall: out of the wall.
    Vec3      wallNormal() const { return m_wallN; }
    // How much of the body the path owns, 1 .. 0: less where the body is
    // really free or meets something. BodyGoal::path wants this number.
    float     pathWeight() const;

private:
    enum { kEvents = 8 };            // start, off, touch, shoulder, back, hip, feet, up
    struct Shape {
        Quat  mean = Quat::identity();
        float flex = 0, headTuck = 0, headTilt = 0, headTurn = 0;
        float hip[2] = {}, knee[2] = {}, splay[2] = {};
    };
    void  shapeAt(float t, Shape& s) const;
    // The trunk, the head and the legs by angles; the pelvis at the origin.
    void  trunkPose(const Shape& s, Pose& p) const;
    void  place(Pose& p, const Vec3& com) const;
    float key(const float* k, float t) const;
    float distAt(float t) const;
    float speedAt(float t) const;
    Vec3  wayAt(float t) const;
    float groundAlong(float dist, const AcroWorld& w) const;
    float second() const { return m_backward ? 0.45f : 0.62f; }   // when the other foot lands, of the rise
    // Height of the centre of mass above a flat ground when the trunk lies on it.
    float carried(const Pose& p, const AcroWorld& w, bool limbs) const;
    AcroWorld plane(const Vec3& at, float y);
    Vec3  slopeAt(const Vec3& at, const AcroWorld& w) const;
    void  settle();
    float restingCom(float t, float* gapBall = nullptr);
    void  legs(float t, Pose& p, const AcroWorld& w);
    void  legsWithin(float dt, Pose& p);
    void  arms(float t, Pose& p, const AcroWorld& w);
    void  clear(Pose& p, const AcroWorld& w) const;
    float standCom() const;
    void  planFeet(const AcroWorld& w);
    void  planHands(float t, const Pose& p, const AcroWorld& w);
    void  finish(RollEnd e);
    // The ground the pose needs under it, moved by `ahead`: how high the world
    // is where the body would lie on it.
    float need(const Pose& p, const Vec3& ahead, const AcroWorld& w, bool limbs);
    // Brings m_floor to it: up before it is met, down no faster than falling.
    // False when the ground is not there any more.
    bool  terrain(const Pose& p, float dt, const AcroWorld& w, bool limbs);
    // The nearest wall in the way. True when the body runs into it for real.
    bool  walls(const Pose& p, float dt, const AcroWorld& w);

    const HumanRig* m_rig = nullptr;
    Physique  m_phys;
    BodyBalls m_shape;
    float     m_k = 1.0f;            // stature over the reference

    RollStart m_in;
    bool      m_backward = false;
    Vec3      m_dir, m_right;        // heading and its right
    int       m_side = 1;            // the shoulder that goes down, body's own side
    float     m_pathSide = 1.0f;     // +1 = that shoulder is right of the heading
    float     m_rel0 = 0.0f;         // facing in the heading's frame at the start
    float     m_relRoll = 0.0f, m_relEnd = 0.0f;
    float     m_T[kEvents] = {};     // when each event is
    float     m_V[kEvents] = {};     // flat speed at each event
    float     m_theta[kEvents] = {}, m_flex[kEvents] = {}, m_tuck[kEvents] = {};
    float     m_bank[kEvents] = {};
    float     m_hip[2][kEvents] = {}, m_knee[2][kEvents] = {};
    float     m_rel[kEvents] = {};

    Pose      m_from, m_work;
    Vec3      m_com0;                // where the centre of mass started
    float     m_y0 = 0, m_vy0 = 0;   // height above ground and climb at the start
    float     m_yOff = 0, m_vyOff = 0;     // ... at take-off
    float     m_yTouch = 0, m_vyTouch = 0; // ... as the palms land
    float     m_yRoll = 0, m_vyRoll = 0;   // ... as the shoulder lands
    float     m_yFeet = 0, m_vyFeet = 0;   // ... as the feet land
    float     m_yUp = 0;
    float     m_floor = 0.0f;        // the ground under the body, as it follows it
    float     m_floorVel = 0.0f;     // ... falling, never positive
    Vec3      m_plane[2];            // a point of it and its rise per metre
    float     m_landing = 0.0f;      // the ground it meant to land on
    bool      m_landed = false;
    Vec3      m_off;                 // kept off a wall by this much
    float     m_pen = 0.0f;          // how far into the wall this frame is
    Pose      m_last;                // the frame before, when there are walls about
    bool      m_haveLast = false;

    Vec3      m_foot0[2];            // ankles at the start
    Quat      m_footRot0[2];
    int       m_push = 0;            // the foot that pushes off last
    Vec3      m_plant[2];            // ankles where they come down
    bool      m_planted = false;
    Vec3      m_palm[2];             // wrists on the ground
    Vec3      m_palmRel[2];          // ... from the shoulder, as they land
    bool      m_palmsSet = false;
    acro::LimbSet m_hold[2];             // the arm as it let go of the ground
    bool      m_held[2] = { false, false };
    acro::LimbSet m_legWas[2];           // the legs of the frame before: a joint turns only so fast
    Vec3      m_legSpin[2][3];           // ... and how fast each is turning, rad/s
    bool      m_haveLegs = false;

    RollPhase m_phase = RollPhase::None;
    RollEnd   m_end = RollEnd::None;
    bool      m_finished = false;
    float     m_t = 0.0f;
    Vec3      m_vel, m_com, m_feet, m_wallN;
    float     m_yawOut = 0.0f;
};

// ---------------------------------------------------------------------------
//  The dive the player asks for.
// ---------------------------------------------------------------------------
struct DiveAsk {
    const Pose* from = nullptr;
    Vec3  vel;                       // the body's velocity, flat
    float yaw = 0.0f;                // facing
    float dirYaw = 0.0f;             // world direction asked for (the stick)
    bool  haveDir = false;           // false = straight ahead
    float crouch = 0.0f;             // 0 upright .. 1 low
    bool  stayDown = false;          // end flat on the front
    bool  keepFacing = false;        // come up facing `yaw` (aiming)
    bool  stayLow = false;           // come up into a crouch
    float strain = 0.0f;             // 0 fresh .. 1 spent
    float limp[2] = { 0, 0 };
};

class Dive {
public:
    void init(const HumanRig* rig, const Physique& phys);
    void reset() { m_roll.reset(); }
    // Can this body dive at all right now?
    bool allowed(const DiveAsk& a) const;
    bool begin(const DiveAsk& a, const AcroWorld& w);
    void update(float dt, const AcroWorld& w, Pose& out) { m_roll.update(dt, w, out); }

    bool active() const { return m_roll.active(); }
    bool consumeFinished() { return m_roll.consumeFinished(); }
    const RollPath& roll() const { return m_roll; }
    RollPath& roll() { return m_roll; }
    // Which of the eight ways it went: 0 ahead, then clockwise from above.
    int  octant() const { return m_octant; }

private:
    const HumanRig* m_rig = nullptr;
    Physique m_phys;
    RollPath m_roll;
    int m_octant = 0;
};

} // namespace pm
