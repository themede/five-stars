// =============================================================================
//  HitReact.h - being hit and staying on your feet.
//
//  Most blows do not put anybody on the ground, and until now they did not do
//  anything you could see either: the health bar moved and the person walked
//  on. This is the part in between. It is a layer over a finished gait pose -
//  no physics world, no clip - and it is two different things on top of each
//  other, because that is what being hit is:
//
//    * the BLOW. An impulse at a point turns the joints under it, by its lever
//      about each of them over the inertia hanging from it. The part that was
//      hit goes first and at once; what it hangs from is dragged after it
//      through the muscles between them, and what hangs from THAT is left
//      behind for a moment. Nobody wrote "the head turns on a punch to the
//      jaw": the jaw is ten centimetres in front of the neck.
//    * the ANSWER. A tenth of a second later the nervous system arrives: fold
//      over a stomach, tuck a chin, take the weight off a leg, get a hand onto
//      the hole. That is a shift of the targets the same joints are sprung to,
//      so the two never fight over a bone.
//
//  A bullet is not a push. Three newton-seconds do not move seventy kilos, and
//  a pistol round that throws a person is a film. What a bullet does is the
//  second half: the muscle it went through jerks, the leg it went through
//  folds, the arm it went through hangs - and then somebody walks away holding
//  their side, which is the part people remember.
//
//  Runs last, after the gait and the fists. The feet stay where the gait put
//  them: the legs are solved again under whatever the hips did.
//
//  Also here, because the fall, the car and the pavement all need it: what
//  part a world point is on, which HitZone that is, and the list of impacts
//  the game feeds into BodyWounds::hitBlunt.
// =============================================================================
#pragma once
#include <cstdint>
#include "BodyTypes.h"
#include "../weapon/WeaponTypes.h"

namespace pm {

// ---------------------------------------------------------------------------
//  Parts, zones and the skin.
// ---------------------------------------------------------------------------
HitZone hitZoneOf(Part p);
int     sideOf(Part p);                 // -1 left, +1 right, 0 in the middle

// Which part a hit is on. The weapon and the fists know a point on a standing
// cylinder, not on a body, so `dir` (the way the blow was travelling) carries
// the point on until it meets somebody. `zone`, when it is known, keeps the
// answer inside it: a round the ballistics called a leg stays a leg.
Part partAt(const HumanRig& rig, const Pose& pose, const Vec3& at, const Vec3& dir,
            HitZone zone = HitZone::Count);

// The nearest point of the body's own surface to `at`, on part `p`, and the way
// out of it. From the measured outline of the body mesh, scaled to the person.
void skinPoint(const HumanRig& rig, const Pose& pose, Part p, const Vec3& at,
               Vec3& onSkin, Vec3& normal);

// ---------------------------------------------------------------------------
//  What the body ran into, for whoever keeps the wounds.
// ---------------------------------------------------------------------------
struct BodyHitImpact {
    Part    part = Part::Chest;
    HitZone zone = HitZone::Body;
    int8_t  side = 0;                   // -1 left, +1 right, as Wound::side
    float   energy = 0.0f;              // J that stayed in the body
    float   speed = 0.0f;               // m/s into the surface
    Vec3    at;                         // world
};

// Turns the per-step contact readings of a sense into a short list of blows.
// One blow is several steps long and a limb rattles on the ground after it, so
// a part's readings are gathered over a short window and reported once.
class HitImpactLog {
public:
    void reset();
    void feed(const BodySense& s, float dt);
    // One blow that did not come through the sense (a fist, a car's edge).
    void add(const BodyHitImpact& i);
    // Hands over what is finished and forgets it. Returns how many.
    int  take(BodyHitImpact* out, int max);

    float minSpeed  = 1.6f;             // m/s: under this it is a touch
    float minEnergy = 4.0f;             // J

private:
    struct Open { bool on = false; float t = 0.0f; BodyHitImpact i; float J = 0.0f; };
    static constexpr int kMax = 32;
    Open m_open[kPartCount];
    BodyHitImpact m_done[kMax];
    int m_n = 0;
};

// ---------------------------------------------------------------------------
//  The layer.
// ---------------------------------------------------------------------------
struct HitReactConfig {
    float punchShare   = 0.42f;   // of a melee impulse that turns joints; the rest
                                  // moves the whole body, which is the solver's
    float reflexDelay  = 0.095f;  // s before anything on purpose happens
    float reflexSpread = 0.035f;  // ... either way, per person and per hit
    float handDelay    = 0.16f;   // s before a hand starts for the wound
    float handTime     = 0.34f;   // s it takes to get there
    float holdTime     = 26.0f;   // s a hand stays on a wound nobody treated
    float flinchSpeed  = 0.62f;   // m/s given to the whole body: more is a step
    float fallSpeed    = 2.20f;   // ... and more than this is the ground
};

class HitReact : public BodyBehaviour {
public:
    void init(const HumanRig* rig, const Physique& phys, uint32_t seed = 1u);
    void reset();

    // A hand that is holding a gun, a wheel or a ledge does not go to a wound.
    void setHandsBusy(bool left, bool right) { m_busy[0] = left; m_busy[1] = right; }

    // Something arrived. `pose` is the pose of this frame, before the layer or
    // after it; `e.part` has to be right (partAt), `e.point` may be off the
    // skin, `e.impulse` gives the direction, `e.energy` the joules of a bullet.
    void hit(const Pose& pose, const BodyEvent& e);

    // The layer itself. Call once a frame on the finished gait pose; the world
    // transforms are valid when it returns. Costs nothing while idle.
    void layer(float dt, Pose& pose);
    bool active() const { return m_awake; }

    // What this hit is to this body: Flinch keeps walking, Balance has to take
    // a step for it, Fall has lost already. The same race as Knockdown's
    // thresholds, read off the speed the whole body is given.
    BodyMode verdict(const BodySense& s, const BodyEvent& e) const;

    // ---- the wounds the hands know about ----------------------------------
    int   wounds() const { return m_woundN; }
    void  bandage();                        // nothing to hold any more
    bool  holding(int hand) const { return m_hand[hand].wound >= 0 && m_hand[hand].w > 0.95f &&
                                                    m_hand[hand].slide < 0.05f; }
    // Where wound `i` is now and which way is out of it. World, on the skin.
    void  woundAt(const Pose& pose, int i, Vec3& at, Vec3& normal) const;
    int   woundOf(int hand) const { return m_hand[hand].wound; }
    Part  woundPart(int i) const { return m_wound[i].part; }

    // ---- what the legs should know ----------------------------------------
    // For Locomotion::setLimp and Character::setHurtScale, for a body that has
    // no BodyWounds of its own (everybody in the crowd).
    float limp() const;
    int   limpSide() const;                 // 0 left, 1 right, -1 both or none
    float speedMul() const;
    float pain() const { return m_pain; }   // 0..1

    // Hands to the wounds and a guarded side, written into somebody else's
    // goal: a body that is going down still holds its stomach.
    void  dress(const BodySense& s, BodyGoal& goal, float weight) const;

    // ---- BodyBehaviour -----------------------------------------------------
    // The gait owns the body in this mode, so the work is in layer(); the goal
    // that comes out is the layered pose, held by the pose and not by physics.
    BodyMode mode() const override { return BodyMode::Flinch; }
    void     begin(const BodySense& s, const BodyEvent& why) override;
    BodyMode update(const BodySense& s, float dt, BodyGoal& goal) override;

    HitReactConfig cfg;

    // The joints that give, root to tip. A child comes after its parent.
    enum J { Hips, Waist, Mid, Ribs, Neck, Head, ShoulderL, ShoulderR, ElbowL, ElbowR, kJ };

private:
    struct Osc3 { Vec3 v, dv; };            // angle and its rate
    struct Osc1 { float v = 0.0f, dv = 0.0f; };

    // One answer: a set of target angles that comes up, stays and goes.
    struct Answer {
        bool  on = false;
        float t = 0.0f, delay = 0.1f, rise = 0.14f, hold = 0.3f, fall = 0.5f;
        Vec3  turn[kJ];
        Vec3  shift;                        // pelvis, yaw frame, metres
        int   buckleLeg = -1;               // waits for that foot to be loaded
        float buckle = 0.0f;                // metres of give in that knee
    };
    struct WoundMark {
        Part  part = Part::Belly;
        Vec3  local, normal;                // in the part's bone frame
        float strength = 0.0f;              // 0..1
        float age = 0.0f;
    };
    struct Hand {
        int   wound = -1;                   // which one it is for
        float coverT = 0.0f;                // over the stomach or the jaw, for a while
        Part  coverPart = Part::Belly;
        float delay = 0.0f, w = 0.0f;       // 0..1 along the way there
        // The place on the skin it is on or going to. Kept while the hand
        // leaves, and slid from the old one when it changes its mind.
        int   id = -1;
        Part  part = Part::Belly;
        Vec3  local, normal = Vec3(0, 0, 1);
        Vec3  off;                          // chest frame
        float slide = 0.0f;
        Vec3  fingers;                      // chest frame, the way they lie
        float need = 0.0f;                  // metres short of the place: the back bends for it
    };

    float rnd01();
    void  addAnswer(const Answer& a);
    // Every joint under a blow of J newton-seconds at `at`, and `shove` m/s for
    // the hips along it.
    void  kick(const Pose& pose, Part part, const Vec3& at, const Vec3& J, float shove, float yaw);
    void  answerPunch(Part part, const Vec3& local, const Vec3& dirL, float s);
    void  answerBullet(Part part, const Vec3& local, const Vec3& dirL, float s);
    void  mark(const Pose& pose, Part part, const Vec3& at, float s);
    void  chooseHands();
    void  step(float h, const Vec3* target, const Vec3& shift, const float* buckle);
    void  legs(Pose& pose, const Vec3* ankle, const Quat* foot, const Vec3* knee) const;
    void  hands(float dt, Pose& pose);
    void  handOnto(Pose& pose, int hand, const Vec3& at, const Vec3& n, float w, float dt);

    const HumanRig* m_rig = nullptr;
    Physique  m_phys;
    float     m_k = 1.0f;
    float     m_I[kJ], m_soft = 1.0f;       // inertia about each joint; how loose
    bool      m_awake = false;
    bool      m_busy[2] = { false, false };

    Osc3      m_joint[kJ];
    Osc3      m_shift;                      // pelvis, yaw frame, metres
    Osc3      m_knee[2];                    // knee displacement, yaw frame, metres
    Osc1      m_give[2];                    // metres the leg is short by
    Osc1      m_flop[2];                    // 0..1, an arm that hangs
    float     m_flopTo[2] = { 0, 0 };
    float     m_stoop[2] = { 0, 0 };        // rad of extra bend for a hand that is short

    static constexpr int kAnswers = 8;
    static constexpr int kWounds = 6;
    Answer    m_answer[kAnswers];
    WoundMark m_wound[kWounds];
    int       m_woundN = 0;
    Hand      m_hand[2];

    float     m_pain = 0.0f;
    float     m_calm = 0.0f;                // s since anything happened
    float     m_footY[2] = { 0, 0 };
    bool      m_footDown[2] = { true, true };
    float     m_ground = 0.0f;
    Vec3      m_mid[kPartCount];             // part's middle from its bone, bind
    float     m_gain = 1.0f, m_quick = 1.0f; // this person
    float     m_handed = 1.0f;
    Pose      m_last;
    uint32_t  m_rng = 1u;
};

} // namespace pm
