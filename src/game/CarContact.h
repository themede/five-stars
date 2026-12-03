// =============================================================================
//  CarContact.h - a person against a car, as a solid.
//
//  A car used to be three different things depending on who asked. To the
//  traffic it was a rail with a box on it. To the player's own car it was a
//  box that pushed people out along its nearest face. To everybody else it
//  was either a wall (standing still) or a ghost (moving faster than a
//  walk): a queue creeping forward at a crawl went straight through the
//  people standing in front of it, and the player could walk through every
//  car in the traffic because nothing ever pushed them out of one.
//
//  Here it is one thing: a box in the ground plane that moves, and turns.
//
//  * The skin of a car moves at the speed of THAT POINT of it, not of its
//    centre. A car pulling out of a side street swings its tail sideways at a
//    speed the centre never has, and that tail is what catches somebody on
//    the kerb.
//  * The body is carried, not ghosted: whatever part of its velocity is
//    going into the bodywork faster than the bodywork is going away is taken
//    out, so a creeping bumper walks a person backwards instead of
//    swallowing them.
//  * A fast car covers more than a body's width in a frame. When the centre
//    of the body is already inside the box, the face it came in through is
//    found by undoing one frame of relative motion - otherwise a bonnet at
//    fifty kilometres an hour squeezes people out of the flank it never
//    touched.
//
//  What the contact MEANS - a nudge, a stagger, the bonnet - is not decided
//  here. This hands back the geometry and the speeds (who was arriving at
//  whom, and how fast), and the crowd hands those to the knockdown solver,
//  which already knows what a bumper at the shins does to a body.
// =============================================================================
#pragma once
#include "../core/Math.h"
#include "Pedestrian.h"      // VehicleSense - the car as a person sees it

namespace pm {

struct CarTouch {
    Vec3  push;              // move the body by this and it stands clear
    Vec3  normal;            // out of the bodywork, towards the body, flat
    Vec3  point;             // on the bodywork, world
    Vec3  skinVel;           // how that point of the bodywork is moving
    float depth = 0.0f;      // how far the body (radius included) was in it
    float arriving = 0.0f;   // m/s the bodywork comes at the body, + = into it
    float walkingIn = 0.0f;  // m/s the body goes into the bodywork (ground frame)
    float closing = 0.0f;    // the two together, never negative
};

// Velocity of the car's skin at a world point: the centre's plus the turn.
Vec3 carPointVel(const VehicleSense& c, const Vec3& at);

// An upright body - a circle of `radius` at `feet` going at `bodyVel` - against
// one car. `skin` is kept clear beyond the radius, so the next frame of a slow
// car is not already a new contact. `dt` is how far back to look for the face
// a fast car came in through. False if they are not touching.
bool carTouch(const VehicleSense& c, const Vec3& feet, const Vec3& bodyVel,
              float radius, float skin, float dt, CarTouch& out);

// Seconds until a body going at `bodyVel` meets this car's box, both on
// straight lines. 0 if already touching, anything above `horizon` if never.
float carTimeToContact(const VehicleSense& c, const Vec3& feet, const Vec3& bodyVel,
                       float radius, float horizon);

} // namespace pm
