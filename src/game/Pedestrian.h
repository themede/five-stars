// =============================================================================
//  Pedestrian.h - the brain of somebody walking through a town.
//
//  The crowd already had a steering brain: pick a point in a circle, walk to it,
//  push past whoever is in the way. That is a brain for a field. A town needs
//  one more thing, and it is the whole difference - the ground is not all the
//  same. There is pavement, which is yours, and there is roadway, which is not,
//  and the only places they meet are the crossings.
//
//  So a pedestrian is a small machine with five states:
//
//      Walk      following a route of pavements and corners to a goal
//      Wait      at the kerb, looking at the traffic, deciding
//      Cross     in the road, on a crossing or a mid-block cut, wanting out
//      Retreat   in the road with no business there: back to the nearest kerb
//      Dodge     a car is going to be where I am in a second and a half
//
//  Two decisions carry most of the realism:
//
//  * GAP ACCEPTANCE, not a light check. A crossing is sampled along its length,
//    and for every sample the walker compares when THEY will be standing there
//    with when the nearest car will. A green man is worth a smaller margin, not
//    a free pass - a car turning across the crossing does not care what the
//    light says, and neither should the person stepping in front of it. The
//    margin also shrinks the longer somebody has been standing at a kerb, which
//    is what turns a patient person into a jaywalker at the twentieth second.
//
//  * THE CROSSINGS ARE THE HANDSHAKE. A walker waiting at one, or standing in
//    one, writes that onto the crossing itself (src/world/Sidewalks.h). The
//    traffic engine reads those two numbers and stops - it has still never
//    heard the word "pedestrian", it has a list of places in the road where
//    somebody might be.
//
//  The module is pure decision making: it is handed a position and a list of
//  moving cars and it hands back a direction and a gait, exactly as WASD would.
//  Who is walking, what they look like and how they are animated is the crowd's
//  business, not this one's.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "../world/Sidewalks.h"

namespace pm {

// A car, as far as somebody on foot is concerned: where it is, where it will be
// in a second, and how much of the road it fills. The crowd is handed these once
// a frame and this module never learns whose they are - the traffic's, or the
// player's.
struct VehicleSense {
    Vec3  pos;                  // centre, world
    Vec3  vel;
    Vec3  fwd = Vec3(0, 0, 1);  // which way it is pointing - a stopped car has
                                // no velocity to read it off, and a stopped car
                                // in the way is still in the way
    Vec3  pred1;                // where the body will be in 1 s, along its path
    Vec3  pred2;                // ... and in 2 s. Zero means "use vel".
    float halfLength = 2.1f;
    float halfWidth  = 0.9f;
    bool  horn = false;         // the driver is telling somebody to move
    float blinker = 0.0f;       // -1 left, +1 right: a turn they have declared

    // The same car as a SOLID, for whoever walks into it or is walked into by
    // it (src/game/CarContact.h). `vel` above is the path over the next second,
    // which is what a crossing decision wants; a shoulder meets what the
    // bodywork is doing right now, and a car turning out of a side street
    // swings its tail sideways at a speed its centre does not have.
    Vec3  bodyVel;              // centre velocity this instant, world
    float yawRate = 0.0f;       // rad/s, + = turning right
    float bumper  = 0.50f;      // m above the ground where it meets a standing leg
    int   rider   = -1;         // entity sitting in it (0 = the player): a car
                                // never shoves its own driver out of the seat
};

// The three dice that make one person walk differently from the next. Every one
// of them is a number a real pedestrian study measures.
struct PedTraits {
    float haste   = 0.5f;       // 0 = strolls, 1 = always in a hurry
    float caution = 0.5f;       // how much margin they want in a gap
    float lawful  = 0.7f;       // 1 = waits for the light, 0 = waits for a gap
};

enum class PedPhase : int { Walk = 0, Wait, Cross, Retreat, Dodge, Idle };

struct Ped {
    PedTraits traits;
    PedPhase  phase = PedPhase::Walk;

    std::vector<WalkStep> path;
    int   at = 0;               // which step of it we are walking to
    Vec3  goal;
    float rethink = 0.0f;       // seconds until this goal is given up on

    int   crossing = -1;        // the crossing being waited at or walked over
    Vec3  fromKerb, toKerb;
    float waited = 0.0f;        // how long at this kerb - patience runs out
    bool  brisk = false;        // this one is being crossed at a trot, and the
                                // gap was judged on that
    float idle = 0.0f;

    float alarm = 0.0f;         // 0..1, how recently a car nearly had them
    float dodgeHold = 0.0f;     // keeps a dodge going a moment after the car
    Vec3  dodgeDir;             // the way out, chosen once per car and kept
    float dare = 0.0f;          // seconds until a mid-block cut is considered

    // Where the body was last frame. The legs already have a speed, and which
    // way out of a car's path is quickest depends on it: a person halfway
    // over at a run gets clear by carrying on, not by turning round.
    Vec3  lastPos;
    bool  haveLast = false;

    bool  crossingNow() const {
        return phase == PedPhase::Cross || phase == PedPhase::Dodge ||
               phase == PedPhase::Retreat;
    }
};

// Everything outside one person that they can see. `walk` is not const: a
// pedestrian writes their intent onto the crossing they are using, and that is
// what the drivers read.
struct PedWorld {
    WalkNet*       walk = nullptr;
    const RoadNet* net  = nullptr;
    const std::vector<VehicleSense>* cars = nullptr;
    Vec3  home;                 // the middle of the patch of town they live in
    float range = 70.0f;        // ... and how far they will wander in it
};

// What comes out: exactly what a controller takes from a stick.
struct PedDrive {
    Vec3  desired;              // world direction, zero to stand still
    int   gait = 0;             // 0 walk, 1 jog, 2 sprint
    bool  faceTraffic = false;  // head turned to look at what is coming
    float faceYaw = 0.0f;       // ... world yaw the HEAD is on; the body stays put
    bool  square = false;       // standing at a kerb: the body squares up to the
    float squareYaw = 0.0f;     // crossing, at this yaw, and the head does the looking
};

// One roll of the dice per person.
void pedestrianRoll(Ped& p, uint32_t& rng);

// Put somebody somewhere sensible and forget whatever they were doing.
void pedestrianStart(Ped& p, const PedWorld& w, const Vec3& pos, uint32_t& rng);

// One person's decisions for one frame. `speed` is what this body walks at,
// which is what a gap has to be measured against: a short person needs a longer
// gap to cross the same road, and that falls out of their own legs.
void pedestrianStep(Ped& p, PedWorld& w, const Vec3& pos, float radius,
                    float speed, float dt, uint32_t& rng, PedDrive& out);

} // namespace pm
