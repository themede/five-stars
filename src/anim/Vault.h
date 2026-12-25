// =============================================================================
//  Vault.h - up onto a thing, or over it.
//
//  Two halves. The first decides what Space does here: decideSpace() looks at
//  the edge ahead, how high it is for THIS body, how much room there is on top
//  for the feet and for the head, and what the ground does beyond, and answers
//  with one word (SpaceMove). The heights are shares of the body's height:
//
//      up to .10    Walk     nothing to climb, the gait takes it
//      .10 to .30   Onto     one foot up, stand on it              (StepUp)
//      .30 to .55   Onto     a hand on the edge, a foot up         (Hand)
//                            at a run a jump, one foot lands on it (Leap)
//      .55 to .80   Onto     both hands, push up, a foot between   (Climb)
//      .80 to 1.35  Hang     not ours: src/body/Climb
//      above        Jump     a plain one
//
//  Thin things with free ground behind are gone Over at a run, and from a stand
//  as well when there is no room on them for the feet: a foot over (Step) or a
//  hand on the top and the legs round its side (Vault).
//
//  The second half is the move. It is not a pose blended to a pose: every foot
//  and hand has a TRACK of places in the frame of the edge - lying still where
//  it carries, on its way where it does not - and the hips have one too. Then
//  the hips give way until everything that carries can be reached, and a heel
//  comes up when the leg is short. So a planted hand stays where it is because
//  nothing moves it, for a short body and a tall one alike.
//
//  Nothing here knows what a bench is: it gets boxes.
//
//  Units: metres, seconds, radians, left-handed, Y up, left is -X.
// =============================================================================
#pragma once
#include <algorithm>
#include "Skeleton.h"
#include "../game/Physique.h"

namespace pm {

struct VaultBox {
    Vec3  center, half;
    float yaw = 0.0f;              // a parked car is not along the axes
    int   id = -1;                 // the caller's: comes back in VaultOffer::id
};

enum class SpaceMove : uint8_t { Jump = 0, Walk, Over, Onto, Hang };
enum class VaultKind : uint8_t { None = 0, Step, Vault, StepUp, Hand, Climb, Leap };

// Where the move is: feet still on the ground, weight on the hands or on the
// foot that is up, on the way over the edge, and coming to rest.
enum class VaultStage : uint8_t { None = 0, Plant, Hang, Swing, Land };

struct VaultConfig {
    float reach         = 0.95f;   // how far ahead the probe looks
    float reachPerSpeed = 0.20f;   // ... and per m/s over 1.5: a runner decides earlier
    float minAlign      = 0.52f;   // facing must point into the face
    float minHeight     = 0.13f;   // under this nothing stops a foot, whoever's it is
    float walkFrac      = 0.10f;   // the table above, shares of the body's height
    float stepFrac      = 0.30f;
    float handFrac      = 0.55f;
    float climbFrac     = 0.80f;
    float hangFrac      = 1.35f;
    float strideFrac    = 0.36f;   // over a thing: up to here a leg goes over it, above a hand helps
    float overThick     = 0.50f;   // thicker than this is not vaulted at a run
    float overMost      = 0.80f;   // ... and this not at all, room on top or not
    float runSpeed      = 2.40f;   // m/s: from here it is a run
    float feetDeep      = 0.27f;   // m of top a shoe needs, of a 1.79 m body
    float feetWide      = 0.34f;   // m for two of them side by side
    float maxDrop       = 1.60f;   // m the ground beyond may lie lower than this side
    float standGap      = 0.42f;   // feet from the face on the far side
    float maxSideSlip   = 0.25f;   // how far past the face edge is still "in front"
};

struct VaultOffer {
    bool      ok = false;          // Vault::begin will take it
    SpaceMove move = SpaceMove::Jump;
    VaultKind kind = VaultKind::None;
    Vec3      approach;            // ground, this side
    Vec3      lip;                 // top of the face, at the contact
    Vec3      land;                // where it ends: on the top, or the ground beyond
    Vec3      normal;              // outward from the box, toward the body
    float     height = 0.0f;       // lip y - ground y
    float     share = 0.0f;        // ... of the body's height
    float     thickness = 0.0f;
    float     width = 0.0f;        // of the face
    float     align = 0.0f;        // facing . -normal
    float     dist = 99.0f;        // feet to the face, metres
    float     room = 0.0f;         // free top beyond `land`, metres
    int       box = -1;            // index in the list that was asked
    int       id = -1;             // VaultBox::id
};

const char* spaceMoveName(SpaceMove m);
const char* vaultKindName(VaultKind k);
const char* vaultStageName(VaultStage s);

// What Space does here. Pure geometry; `bodyHeight` is soles to crown. The
// offer is filled for Over, Onto (ok) and Hang (lip, normal, height; not ok:
// somebody else's move). `heightFn` is the ground on this side and beyond.
VaultOffer decideSpace(const Vec3& feet, float yaw, float groundY, float speed,
                       float bodyHeight, const VaultBox* boxes, int count,
                       const VaultConfig& cfg = VaultConfig(),
                       float (*heightFn)(void*, float, float) = nullptr,
                       void* heightUser = nullptr);

// The same from a stand, and only what Vault can do itself.
VaultOffer findVault(const Vec3& feet, float yaw, float groundY,
                     float bodyHeight, const VaultBox* boxes, int count,
                     const VaultConfig& cfg = VaultConfig(),
                     float (*heightFn)(void*, float, float) = nullptr,
                     void* heightUser = nullptr);

// A few numbers against time. Two equal keys in a row are exactly still, and
// nothing between two keys goes past either of them.
template <int N> struct VaultTrack {
    static constexpr int kMost = 14;
    float t[kMost] = {};
    float v[kMost][N] = {};
    float in = 0.0f, out = 0.0f;   // slope of channel 0 at both ends
    int   n = 0;
    void  clear() { n = 0; in = out = 0.0f; }
    void  key(float at, const float (&x)[N]);
    void  sample(float at, float (&x)[N]) const;
};

class Vault {
public:
    void init(HumanRig* rig);
    void reset();

    void setBody(const Physique& p);
    void setBody(float height, float mass = kRefMass);
    float bodyHeight() const { return m_height; }

    VaultOffer probe(const Vec3& feet, float yaw, float groundY,
                     const VaultBox* boxes, int count,
                     float (*heightFn)(void*, float, float) = nullptr,
                     void* heightUser = nullptr, float speed = 0.0f) const;

    // Starts the move. False if the offer is not ours or a move is already on.
    // `speed` is how fast the body arrives, m/s. `now` is the pose on the
    // screen: the feet start from where they really are.
    bool begin(const VaultOffer& o, const Vec3& feet, float yaw, float speed = 0.0f,
               const Pose* now = nullptr);

    // The box moved: everything goes with it.
    void carry(const Vec3& d);

    bool       active() const { return m_stage != VaultStage::None; }
    VaultStage stage() const { return m_stage; }
    VaultKind  kind()  const { return m_offer.kind; }
    bool       onto()  const { return m_offer.move == SpaceMove::Onto; }
    const VaultOffer& offer() const { return m_offer; }

    Vec3  feet() const { return m_feet; }
    // For HeroMotion::floorUnder: the lowest ground of the move. feet() rises
    // with the hips, and a floor that did would lift the foot he still stands on.
    float floorY() const { return m_at.y + std::min(m_low, 0.0f); }
    float yaw()  const { return m_yaw; }
    int   lead() const { return m_last; }       // the foot that lands last, 0 left
    float u()    const { return m_u; }          // 0..1 through the whole move
    float time() const { return m_T; }          // s, all of it
    float lipClearance() const { return m_clear; } // how far the pelvis is above the lip
    // What carries: 1 on its place, 0 free. Place: under the ball, under the palm.
    float footHold(int side) const { return m_footHold[side]; }
    float handHold(int side) const { return m_handHold[side]; }
    Vec3  footPlace(int side) const { return m_ball[side]; }
    Vec3  handPlace(int side) const { return m_palm[side]; }
    // Where the point under the palm is in a drawn pose, to hold against handPlace().
    static Vec3 palmOf(const HumanRig& rig, const Pose& p, int side);
    static Vec3 ballOf(const HumanRig& rig, const Pose& p, int side);

    // XZ speed at the end of it: the gait takes over with this.
    Vec3  leftoverVel() const { return m_leftover; }

    // What the legs have to catch at the end. Hands take a vault, a step is
    // planted, and on top of a thing nothing has fallen; but a drop beyond a
    // fence is still a drop.
    struct Landing {
        VaultKind kind = VaultKind::None;
        float drop = 0.0f;         // lip.y - land.y, metres
        float bank = 0.0f;         // approach.y - land.y, metres
        float speed = 0.0f;        // leftover XZ, m/s
        float effective = 0.0f;    // metres the legs actually catch
        float landVy = 0.0f;       // -sqrt(2 g effective)
    };
    const Landing& landing() const { return m_landing; }

    // Shin-height on dry shoes, then wet / limp / leftover shrink it.
    float absorbDrop(float grip, float limp) const;
    bool  shouldTrip(float grip, float limp) const;
    float tripStrength(float grip, float limp) const;

    // True on the single frame the move finished. Clears itself.
    bool consumeFinished() { const bool f = m_finished; m_finished = false; return f; }

    // Advances the move and writes the pose. The caller teleports the
    // controller onto feet() afterwards, the same way VehicleEntry does.
    void update(float dt, Pose& out);

    VaultConfig cfg;

private:
    // Channels. All places are in the frame of the edge: s ahead from the
    // face, x to the right along it, y above the ground he starts from.
    enum { S, X, Y };
    enum { Pitch = 3, Bend, Roll, Twist, ArmL, ArmR, BodyN };   // hips and trunk
    enum { Toe = 3, Turn, Hold, FootN };                        // the ball of a foot
    using Body = VaultTrack<BodyN>;
    using Foot = VaultTrack<FootN>;
    using Hand = VaultTrack<1>;                                 // how much it is on its place

    void  plan(const Pose* now);
    void  planStepUp(float t0), planHand(float t0), planClimb(float t0), planLeap(float t0);
    void  planStride(float t0), planAcross(float t0), planVault(float t0);
    void  body(float t, float s, float x, float y, float pitch, float bend,
               float roll = 0, float twist = 0, float armL = 0, float armR = 0);
    void  still(int f, float until);            // stays where it is until then
    void  push(int f, float at, float toe);     // the heel comes up, the ball stays
    void  pass(int f, float t, float s, float x, float y, float toe);
    void  put(int f, float t, float s, float x, float y);
    void  up(int f, float t0, float t1, float s, float x, float clear, float wide = 0);     // from the ground on to the top
    void  hold(int h, float from, float on, float off, float gone, float s, float x);
    void  setTimes(float a, float b, float c);
    void  buildPose(Pose& pose);
    float inside(const Vec3& p, float skin) const;                  // how deep in the thing, m
    float turnOut(const Vec3& root, const Vec3& end, const Vec3& pole, float side, float L1, float L2, float skin, bool shin) const;
    void  planElbowsAndKnees();
    void  planHands();
    void  planLag();
    Vec3  world(float s, float x, float y) const;
    void  writeLanding();

    HumanRig*  m_rig = nullptr;
    Physique   m_phys;
    float      m_height = kRefHeight;
    VaultOffer m_offer;
    VaultStage m_stage = VaultStage::None;

    // the frame of the edge
    Vec3       m_at, m_ahead = Vec3(0, 0, 1), m_side = Vec3(1, 0, 0);
    float      m_yaw1 = 0.0f, m_yaw0 = 0.0f;
    // this body
    float      m_k = 1.0f, m_stand = 0.965f, m_foot = 0.115f;
    float      m_top = 0.0f, m_deep = 0.0f, m_end = 0.0f, m_low = 0.0f, m_endX = 0.0f;
    float      m_pace = 1.0f;      // how much quicker than from a stand
    int        m_lead = 1, m_last = 0;      // the foot that goes first; that lands last

    Body       m_body;
    Foot       m_feetT[2];
    Hand       m_handT[2];
    float      m_palmS[2] = {}, m_palmX[2] = {};
    float      m_knee[2][4] = {};  // a hand on his own knee: from, on, off, gone
    float      m_kneeW[2] = {};
    // How far the knees and the elbows turn out so as not to go into the thing,
    // worked out for the whole move before it starts: a knee makes way early.
    static constexpr int kOut = 48;
    float      m_out[4][kOut + 1] = {};
    bool       m_measure = false, m_loose = false;
    // Feet and hands that hold keep the hips from where they would be; let go,
    // the hips catch up over a while and are not thrown there.
    Vec3       m_gave, m_lag[49];
    float      m_short[2] = {};    // by how much an arm does not reach, m
    float      m_need[4] = {};
    float      m_cut[3] = {};      // ends of Plant, Hang, Swing, s

    Vec3       m_feet, m_ball[2], m_palm[2];
    float      m_footHold[2] = {}, m_handHold[2] = {};
    float      m_yaw = 0.0f;
    float      m_speed = 0.0f;     // as it arrived
    float      m_t = 0.0f, m_T = 1.0f, m_u = 0.0f;
    float      m_clear = 0.0f;
    Vec3       m_leftover;
    bool       m_finished = false;
    Landing    m_landing;
};

} // namespace pm
