// =============================================================================
//  Fist.h - a punch is a fist on somebody's skin.
//
//  Melee throws the arm: how fast, how heavy, how long. This file gives the
//  arm somebody to hit. Everything here is asked of the BodyShape, the capsules
//  on the finished pose, so what counts as a hit is what is seen as one:
//
//    stance   how far to stand for the punch one has in mind, by the length of
//             one's own arm and the skin of the other person, not by cylinders;
//    throw    which punch really reaches from here, and at what: the face, the
//             chest or the belly of the living body, whatever its height;
//    aim      the place, followed while the punch is on its way, but no faster
//             than an arm can be corrected: whoever steps aside is missed;
//    guard    the forearm of whoever is covered goes to meet the blow;
//    meet     the path of every fist through the frame against every body near
//             it. The first skin on the way stops it, takes it, and says with
//             which part. No skin, no hit.
//
//  Order of a frame:
//      stance, throw                           with the steering
//      aim, guard            before Melee::update
//      gait -> Melee::update -> HitReact::layer
//      meet                  once, when EVERYBODY's pose is finished
//
//  It writes only the arms that are up, and only to bring a fist back out onto
//  the skin. No allocation. Wiring: docs/touch/fist.md.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "BodyShape.h"
#include "../anim/Melee.h"

namespace pm {

class HitReact;

// How deep knuckles press before the body has stopped them, metres.
constexpr float kFistPress = 0.010f;

// What the fists of one person remember from frame to frame.
struct FistState {
    // --- what they have in mind ---
    PunchKind plan = PunchKind::Jab;
    Part  want = Part::Head;            // and where: decides how close they step
    bool  planned = false;
    float planAge = 0.0f;               // s: a hook nobody walks into is given up
    // --- the punch on its way ---
    Part  part = Part::Head;            // what it is aimed at
    Vec3  spot;                         // centre of the fist when it touches, world
    Vec3  way = Vec3(0, 0, 1);          // the way it is travelling there, unit
    bool  aiming = false;
    float tell = 0.0f;                  // 0..1: how well it is hidden, see fistGuard
    // --- the last finished frame ---
    Vec3  fist[2], pos;
    bool  seen = false;
    uint32_t rng = 1u;

    void reset() { const uint32_t r = rng; *this = FistState(); rng = r; }
    float rnd();                        // 0..1
};

// Where the body of somebody whose pose is a frame old is now.
BodyShape shapeAt(const HumanRig& rig, const Pose& pose, const Vec3& pos);

// ---- keeping one's distance ------------------------------------------------
struct FistStance {
    float along = 0.0f;                 // -1..1: step back .. step in, of a walk
    bool  ready = false;                // the punch in mind lands from here
    float gap = 0.0f;                   // shoulder to skin, metres
};
// `heavy` 0..1: how often they go for a big one. `pos` and `yaw` are the feet.
FistStance fistStance(FistState& st, const Melee& me, const HumanRig& rig, const Vec3& pos,
                      const BodyShape& foe, float heavy, float dt);

// ---- throwing one ----------------------------------------------------------
// The punch in mind, or the nearest one to it that reaches. With `force` (the
// player pressed the button) something is thrown even at thin air.
// `look`: where the player looks, picks the height; null = the dice.
bool fistThrow(FistState& st, Melee& me, const HumanRig& rig, const Pose& pose, float yaw,
               const BodyShape& foe, bool force = false, const Vec3* look = nullptr);

// Every frame before Melee::update, for as long as there is somebody to hit.
void fistAim(FistState& st, Melee& me, const HumanRig& rig, const Pose& pose, float yaw,
             const BodyShape& foe, float dt);

// Every frame before Melee::update of the one who may be hit. `skill` is the
// share of blows they read in time; past the others the guard is where it was.
void fistGuard(Melee& me, const HumanRig& rig, const Pose& pose, float yaw,
               const FistState& attacker, const Melee& attackerFists, float skill = 0.45f);

// The skin of a closed hand, for a mesh without finger joints: folds both hands
// in the finished palette by Melee::clenched(). `meshRig` is the rig the MESH
// was made around, the one skinningMatrices was called with.
void fistClench(const HumanRig& meshRig, const Melee& fists, std::vector<Mat4>& palette);

// ---- meeting ---------------------------------------------------------------
struct FistMan {                        // one person near a fight
    int    id = -1;
    const HumanRig* rig = nullptr;
    Pose*  pose = nullptr;
    Melee* fists = nullptr;             // null: only somebody who can be hit
    FistState* state = nullptr;         // null with it
    HitReact*  react = nullptr;         // may be null
    Vec3   pos;                         // feet
    float  yaw = 0.0f;
    bool   down = false;                // on the floor: their own fists are nothing
};

struct FistHit {
    int   by = -1, who = -1;            // FistMan::id
    int   byIndex = -1, whoIndex = -1;  // place in the list
    int   hand = 1;
    PunchKind kind = PunchKind::Jab;
    Part  part = Part::Chest;           // what it landed on
    bool  guarded = false;              // on the arm of somebody who is covered
    Vec3  point, normal;                // on the skin; the way out of it
    Vec3  dir;                          // the way the fist was going
    float speed = 0.0f;                 // m/s
    float impulse = 0.0f;               // N s the fist carried; the guard is not in it
    float height = 0.0f;                // of the point above the feet of the one hit
    // The same as a Strike, for code that takes one.
    Melee::Strike strike() const;
};

// Everybody within a couple of metres of a raised fist, poses finished. Stops
// the fists, tells Melee and HitReact, returns the hits.
int fistMeet(FistMan* men, int n, float dt, FistHit* out, int max);

} // namespace pm
