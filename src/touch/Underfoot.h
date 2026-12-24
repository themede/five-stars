// =============================================================================
//  Underfoot.h - people on the ground, and everybody who has to get past them.
//
//  To the crowd a person lying down was still an upright cylinder at the hips:
//  the legs and the head did not exist, so people walked through them. Here a
//  lying person is the body that is drawn (BodyShape), and the rules are the
//  ones people live by:
//
//      legs and arms   stepped over: the foot goes up, across and down BESIDE
//                      them, never into them;
//      the trunk       walked round, by the feet or past the head;
//      at a run        nobody looks down: the toe meets the body and
//                      Knockdown::trip has the rest;
//      falling         onto somebody hits them once, as hard as it was;
//      lying           two who fell together end up beside each other;
//      getting up      whoever stands on the spot steps off it.
//
//  Two halves. FloorPeople is one per world: who is down, the shape of each,
//  and the rules between pairs. Underfoot is one per person: a layer over the
//  finished pose, after the gait or the knockdown has written it. With nobody
//  lying near, neither touches anything, to the last bit.
//
//  How it is wired into Crowd and main: docs/touch/floor.md.
// =============================================================================
#pragma once
#include <vector>
#include "BodyShape.h"
#include "../anim/Knockdown.h"
#include "../anim/Locomotion.h"
#include "../game/Character.h"

namespace pm {

// Somebody who takes part, as the owner of the people hands them over.
struct FloorMan {
    int             id = -1;             // entity; the player is 0
    const HumanRig* rig = nullptr;
    const Pose*     pose = nullptr;      // as drawn last frame
    Character*      ctrl = nullptr;
    Knockdown*      fall = nullptr;      // may be null: then nothing knocks them over
    float           raised = 0.0f;       // Underfoot::raised()
};

// Somebody off their feet: falling, lying or getting up.
struct LowBody {
    int       id = -1;
    FallPhase phase = FallPhase::Down;
    float     rise = 0.0f;               // 0..1 through the get up
    float     age = 0.0f;                // s since they left their feet
    float     floorY = 0.0f;
    float     raised = 0.0f;             // m they are held up by somebody under them
    BodyShape shape;
    // Flat on the ground, or so nearly that a foot goes over and not round.
    bool lying() const { return phase == FallPhase::Down || (phase == FallPhase::Rising && rise < 0.30f); }
};

class FloorPeople {
public:
    // Once a frame, before meet(): everybody, on the positions of this frame.
    void gather(const FloorMan* men, int n, float dt);
    // The rules for every pair with somebody low in it. Moves controllers and
    // starts falls; Crowd::pushApart must leave these pairs alone (low(id)).
    void meet(float dt);

    const std::vector<LowBody>& bodies() const { return m_low; }
    const LowBody* low(int id) const;

    // The whole of a lying body as a box on the ground, for somebody who plans
    // their way ahead: centre, axis, half sizes.
    static void box(const LowBody& b, Vec3& centre, Vec3& fwd, float& halfLen, float& halfWide);

    // The way somebody is asking to go, bent round the trunks in front of them:
    // over the legs or past the head, whichever is nearer. For the player, who
    // has no route of their own. Same length as it came.
    Vec3 bend(int self, const Vec3& pos, const Vec3& want) const;

    // --- readouts of the last meet() ---
    int hits() const { return m_hits; }          // people struck by somebody falling
    int trips() const { return m_trips; }

    struct Config {
        float walkRoom  = 0.20f;     // m from the skin of a trunk to the middle of a walker
        float tripSpeed = 2.80f;     // m/s at 1.79 m: a trunk met faster is a fall
        float share     = 0.45f;     // of the falling body's mass is behind the blow
        float blowTop   = 8.0f;      // m/s a body can come down on somebody at
        float partSpeed = 1.40f;     // m/s two lying bodies come apart at, at most
        float asideSpeed = 1.10f;    // m/s somebody steps off a riser's spot
        float riserRoom = 0.58f;     // m between somebody getting up and a bystander
        float stirs = 0.35f;         // s before the get up that a bystander steps back
        float upRoom = 0.76f;        // and once they are up: two pairs of arms hang there
    } cfg;

private:
    struct Pair {
        int   a = -1, b = -1;
        bool  hit = false, dir = false;
        Vec3  way;
    };
    struct Man { FloorMan m; int low = -1; };
    Pair& pairOf(int a, int b);
    void  walker(const LowBody& b, Man& w, float dt);
    void  falling(const LowBody& b, Man& who, Man& w, float dt);
    void  rising(const LowBody& b, Man& who, Man& w, float dt);
    void  bothLow(const LowBody& a, Man& ma, const LowBody& b, Man& mb, float dt);

    std::vector<Man>     m_men;
    std::vector<LowBody> m_low, m_was;
    std::vector<Pair>    m_pairs;
    int m_hits = 0, m_trips = 0;
};

class Underfoot {
public:
    void init(const HumanRig* rig) { m_rig = rig; reset(); }
    void reset();

    // Over a pose the gait has just written (world transforms valid).
    void walk(float dt, const FloorPeople& floor, int self, const CharacterState& cs,
              const Locomotion& loco, Pose& pose);
    // Over a pose the knockdown has just written: somebody who comes down across
    // a body lies on it and slides off, instead of sinking into it.
    void fall(float dt, const FloorPeople& floor, int self, const Knockdown& fall, Pose& pose);

    // The toe met somebody at a run. Same consume pattern as Locomotion::Snag;
    // `strength` is for Knockdown::trip.
    bool  consumeTrip(float& strength);
    float raised() const { return m_raised; }
    bool  busy() const { return m_busy; }        // the pose is not the gait's own

    struct Config {
        float clear     = 0.025f;    // m of air under a sole that goes over a limb
        float beside    = 0.012f;    // m between a planted foot and skin
        float late      = 0.21f;     // m the shin leans over the toes before the foot leaves
        float early     = 0.13f;     // m it leans back over the heel when the foot lands
        float back      = 0.04f;     // m a foot with somebody at its toes is drawn back first
        float reachOn   = 0.55f;     // m a plant may move to find a free spot
        float stride    = 0.85f;     // m between the feet before a step counts as too long
        float wide      = 1.50f;     // and what each metre over that costs a spot
        float limbTrip  = 4.40f;     // m/s at 1.79 m: a limb met faster is a fall
        float trunkTrip = 3.60f;
    } cfg;

private:
    struct Foot {
        float back = 0.0f;                   // how much of cfg.back there is room for
        bool  swinging = false;
        float t = 0.0f, dur = 0.35f; // s into the swing, and how long it is
        Vec3  off, want;             // where the plant is against the gait's
        float lift = 0.0f;           // m the sole is held over the floor
        // The path over somebody: from where, since when, how high, and when
        // (t) the foot is how far (e) at the near and the far edge of them.
        bool  over = false, own = false;     // own: a step the gait knows nothing of
        Vec3  from, at;
        float t0 = 0.0f, high = 0.0f, t1 = 0.3f, e1 = 0.3f, t2 = 0.7f, e2 = 0.7f;
    };
    int   nearCaps(const FloorPeople& floor, int self, const Vec3& at, float reach,
                   TouchCap* out, Part* part, int max) const;
    float plantDepth(const Vec3& sole, float yaw, float further, const TouchCap* c, int n) const;
    Vec3  freeSpot(const Vec3& plant, float yaw, const CharacterState& cs, int side,
                   const Vec3& other, const Vec3& last, const TouchCap* c, int n) const;
    float liftOver(const Vec3& sole, float yaw, const TouchCap* c, int n) const;

    const HumanRig* m_rig = nullptr;
    Foot  m_foot[2];
    Vec3  m_hips;                    // the pelvis against the gait's, m
    float m_drop = 0.0f;
    float m_raised = 0.0f, m_tip = 0.0f;
    Vec3  m_rest, m_root;
    bool  m_haveRoot = false;
    float m_trip = 0.0f;
    Vec3  m_toe[2];
    bool  m_haveToe = false, m_busy = false;
};

} // namespace pm
