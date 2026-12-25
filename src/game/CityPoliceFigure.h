// =============================================================================
//  CityPoliceFigure.h - one of the services' people as he is drawn, and what he rides.
//
//  A figure is an EventPerson, so whatever the events and the folk can do he can do too:
//  walk, run, sit, drink a coffee. PoliceDo is what only they do, most of it with the
//  arms and over any legs. PoliceWear is what he has on, laid over a plain body.
// =============================================================================
#pragma once
#include <vector>
#include "CityEvents.h"

namespace pm {

enum class PoliceDo : uint8_t {
    Nothing = 0,                 // the EventPerson as he is
    // with the arms, whatever the legs do
    Radio,                       // the left hand at the set on the shoulder, the head bent to it
    Pad,                         // a ticket: a pad in the left hand, a pen in the right
    Halt,                        // a palm held out
    Point,                       // at `hold`
    Torch,                       // a torch at the height of the ear, on `hold`
    Stunner,                     // both hands ahead, on `hold`
    HandsUp, Cuffed,             // over the head; behind the back
    Lead,                        // the right hand on somebody's arm just ahead
    Pull,                        // both hands on him
    Litter,                      // the poles of a stretcher, both arms down
    Carry,                       // a case in the right hand
    Salute, Knock, Belt,         // thumbs in the belt
    Wrench,                      // round a key that stands before him: `level` is its turn
    Comfort,                     // a hand on a shoulder
    // with the whole body
    Kneel, Press,                // by somebody who lies there; and his weight on the chest
    Lie, LieSide, SitGround,
    Mounted,                     // astride: the ground under him is the horse's
    Count
};

enum class PoliceWear : uint8_t { Plain = 0, Officer, OfficerVest, Sergeant, Rider, Warden, Tow, Medic, Fireman, FireChief, Count };

// Pieces of dress, each hung on one bone.
enum class PoliceThing : uint8_t {
    Cap = 0, CapWhite, RideHelmet, FireHelmet, FireHelmetChief, WardenCap, KnitCap,          // head
    Badge, RadioMic, VestHi, VestBlue, VestMedic, CoatFront, AirBottle, MedicPack,            // chest
    Belt, CoatSkirt,                                                                        // hips
    StripeUp, StripeLow, Chevron,                                                            // upper arm, forearm
    LegStripe, Boot, Toecap,                                                                         // shin, foot
    // in the hand or standing about
    Torch, Stunner, Pad, Pen, Cuffs, Case, Litter, LitterLegs, Blanket, Wrench, Hook, Notice, Drip, Mask, HoseKey, Cutter, Loot,
    Count
};
constexpr int kPoliceThings = (int)PoliceThing::Count;

struct PoliceFigure {
    EventPerson body;
    PoliceDo   does = PoliceDo::Nothing;
    PoliceWear wear = PoliceWear::Plain;
    PoliceThing held = PoliceThing::Count;                    // in the right hand, when `does` holds nothing
    bool     lit = false;                                     // a torch that burns
    bool     vest = false;                                    // over the dress, at night and in the road
    uint8_t  woman = 0, outfit = 0, skin = 0;                 // as Soldier::drawPedestrian has them
    int      man = -1;                                        // whose number for ray(), hurt()
    float    flinch = 0.0f;
    bool     mounted = false;                                 // astride, whatever the arms do
};

// A horse. `travel` is the metres it has gone, and its legs come from that.
struct PoliceMount { Vec3 pos; float yaw = 0.0f, travel = 0.0f, speed = 0.0f, head = 0.0f, pitch = 0.0f; uint8_t coat = 0; uint32_t seed = 1; };
constexpr float kMountSeat = 1.56f;                           // where a rider's hips are over the ground

struct PoliceCopter {
    Vec3  pos, vel;
    float yaw = 0.0f, pitch = 0.0f, roll = 0.0f, spin = 0.0f;
    Vec3  beam;                                               // where its light falls, on the ground
    bool  light = false;
};

struct PolicePieceAt { PoliceThing what; Mat4 at; };
// The body at a moment, his things in body space, metres. `held` is what the events' poses hold.
void policePose(const PoliceFigure& f, double seconds, FolkPose& out, std::vector<EventPiece>& held, std::vector<PolicePieceAt>& things);

} // namespace pm
