// =============================================================================
//  FolkPose.h - what the folk of the district do with their bodies.
//
//  A pose is a pure function: an act, a time, who it is and what stands round
//  them (a seat this high, a table that far off, a strap to hold). The same
//  arguments give the same body, so nothing has to be stored for somebody nobody
//  looks at, and a test can ask for any moment of any act.
//
//  Everything is worked out on one rig, the reference body, and made taller or
//  shorter at the very end by one factor. Whatever has a size of its own (a seat,
//  a newspaper) is handed in and out in metres.
//
//  Body space: the feet at the origin, facing +z, x to the right, y up.
// =============================================================================
#pragma once
#include <cstdint>
#include "../anim/Skeleton.h"

namespace pm {

enum class FolkAct : uint8_t {
    // on their feet, with nothing to do
    Stand = 0, ArmsFolded, Pockets, OnHips, Phone, Call, Paper, Cup, Lean, Bags, Strap, Pole, Wait, Gaze, Photo, Talk, Clap, Bow,
    // sitting: a bench, a chair, a table, a stool, a step, a train
    Sit, SitCrossed, SitPhone, SitPaper, SitBook, SitTalk, SitTable, SitEat, SitDrink, SitRead, SitType, SitStool, SitSteps, SitDoze,
    // at work
    Counter, Wipe, Till, Cook, Sweep, Tray, Barber, Shelf,
    // for pleasure, or for coins in a hat
    Sax, Violin, Buckets, Guitar, Dance, Dribble, Stretch, Box, Kneel,
    Count
};
constexpr int kFolkActs = (int)FolkAct::Count;
const char* folkActName(FolkAct a);
constexpr bool folkSits(FolkAct a) { return (a >= FolkAct::Sit && a <= FolkAct::SitDoze) || a == FolkAct::Buckets; }

// Things made for hands. Each is a model of its own (FolkProps.h).
enum class FolkProp : uint8_t {
    Phone = 0, Paper, Book, BookFlat, Cup, Mug, Glass, Fork, Plate, Bag, Case, Broom, Tray, Cloth, Pan, Spatula, Scissors, Carton,
    Sax, Violin, Bow, Buckets, Stick, Guitar, Ball, Umbrella, Camera, Count
};
constexpr int kFolkProps = (int)FolkProp::Count;

// How somebody on the move carries themselves.
enum class FolkCarry : uint8_t { Free = 0, Phone, Bag, Case, Cup, Paper, Tray, Umbrella, Count };

struct FolkWho {
    uint32_t seed = 1;             // habits, rhythm, which foot
    float    scale = 1.0f;         // stature over the reference 1.79 m
    uint32_t pair = 0;             // two who talk share it
    int      role = 0;             // ... and are 0 and 1
};

// What the body has to fit. Metres, body space.
struct FolkFit {
    float seat = 0.46f;            // the cushion over the feet
    float table = 0.0f;            // the top of what is in front; 0: nothing there
    float tableAt = 0.40f;         // its near edge, ahead of the hips (sitting) or the feet
    float wall = 0.30f;            // what Lean leans on, behind the feet
    float rest = 0.0f;             // a rung for the feet of whoever sits high; 0: the floor
    float sway = 0.0f;             // aboard something that moves
    Vec3  hold = Vec3(0.25f, 1.82f, 0.10f);       // a strap or a pole
};

struct FolkItem {
    FolkProp prop = FolkProp::Phone;
    Vec3 pos;                      // metres, body space
    Quat rot;
    int  hands = 0;                // bit 0: the left hand holds it, bit 1: the right
    Vec3 grip[2];                  // ... at these places
};

struct FolkPose {
    static constexpr int kItems = 4;
    Pose     pose;                 // the 26 deform bones on folkRig(), world parts only
    FolkItem item[kItems];
    int      items = 0;
    float    scale = 1.0f;

    FolkPose();
    Vec3 joint(int bone) const { return pose.worldPos[(size_t)bone] * scale; }      // metres
};

const HumanRig& folkRig();
// Where the bar a hand is closed round passes: metres, body space.
Vec3 folkPalm(const FolkPose& p, int side);

void folkPose(FolkAct act, float t, const FolkWho& who, const FolkFit& fit, FolkPose& out);

// A moment of a walk, as FolkGait has it: the feet are where they are, and the
// body goes over them.
struct FolkStride {
    Vec3  ankle[2];                // metres, body space
    float pitch[2] = { 0, 0 };     // toes down +
    float yaw[2] = { 0, 0 };
    float phase = 0.0f;            // 0..1: 0 the left heel comes down
    float going = 0.0f;            // 0 standing .. 1 at full stride
    float turn = 0.0f;             // into a bend, + right
    float hips = 9.0f;             // no higher than this over the origin, metres
    Vec3  look;                    // a direction the head would like, body space; zero: ahead
};
void folkWalk(const FolkStride& s, FolkCarry carry, float t, const FolkWho& who, FolkPose& out);

// The palette for a mesh made round `mesh`, the body standing at `place` (rigid).
void folkBones(const FolkPose& p, const HumanRig& mesh, const Mat4& place, Mat4* out);

} // namespace pm
