// =============================================================================
//  NyWagon.h - the working vehicles of New York, as models to be placed.
//
//  A wagon is a body and the pieces that move on it: wheels, a drum, a ladder, a
//  door, a pair of pedalling legs. Which piece moves how is said once, here, by a
//  WagonMove; poseWagon() turns a state (where it is, how far its wheels have
//  turned, how far its work has got) into one transform a piece. Nothing in this
//  file knows who drives.
//
//  x right (the kerb side), y up, z forward, origin on the road under the middle of
//  the body. A trailer has its origin under its kingpin and reaches back from there.
//
//  Sizes are apart from the geometry and cost nothing, so that whoever drives them
//  (src/game/CityService) need not link a single triangle.
// =============================================================================
#pragma once
#include <cmath>
#include <functional>
#include <memory>
#include <vector>
#include "NyDetail.h"

namespace pm {

enum class WagonKind : int {
    BoxLorry = 0, Refuse, FireEngine, Ambulance, PoliceCar, PoliceVan, Artic, Tanker, Flatbed, Mixer,
    Tow, Sweeper, FoodTruck, SchoolBus, Coach, Motorcycle, Scooter, Courier, Pedicab, Carriage, Count
};
constexpr int kWagonKinds = (int)WagonKind::Count;

struct WagonSize {
    const char* name;
    float half, wide, high;              // half length, half width, whole height, m
    float front, rear;                   // the axles, along z; of a pair at the back, between them
    float wheel;                         // radius
    float mass;
};
inline const WagonSize& wagonSize(WagonKind k) {
    static const WagonSize size[kWagonKinds] = {
        { "box lorry",    3.98f, 1.18f, 3.35f,  2.55f, -1.95f, .46f,  7500.0f },
        { "refuse lorry", 4.60f, 1.25f, 3.45f,  2.95f, -1.75f, .50f, 16000.0f },
        { "fire engine",  4.98f, 1.25f, 3.25f,  2.60f, -2.55f, .52f, 17000.0f },
        { "ambulance",    3.30f, 1.10f, 2.95f,  2.12f, -1.72f, .39f,  5200.0f },
        { "patrol car",   2.52f, 0.95f, 1.66f,  1.52f, -1.46f, .345f, 1950.0f },
        { "patrol van",   2.95f, 1.02f, 2.62f,  1.92f, -1.62f, .37f,  3300.0f },
        { "lorry",        3.05f, 1.25f, 3.75f,  2.05f, -1.45f, .51f, 24000.0f },
        { "tanker",       4.30f, 1.22f, 3.05f,  2.80f, -1.95f, .50f, 17000.0f },
        { "flatbed",      4.40f, 1.24f, 2.75f,  2.95f, -1.95f, .48f, 12000.0f },
        { "mixer",        4.60f, 1.25f, 3.70f,  2.95f, -1.70f, .52f, 22000.0f },
        { "tow truck",    3.90f, 1.20f, 2.85f,  2.55f, -1.75f, .47f,  8500.0f },
        { "sweeper",      2.74f, 1.15f, 2.95f,  1.45f, -1.35f, .42f,  8000.0f },
        { "food truck",   3.70f, 1.15f, 3.20f,  2.15f, -1.85f, .40f,  5500.0f },
        { "school bus",   5.30f, 1.22f, 3.15f,  3.35f, -2.75f, .48f, 10500.0f },
        { "coach",        6.15f, 1.27f, 3.55f,  3.70f, -2.70f, .51f, 15500.0f },
        { "motorcycle",   1.10f, 0.40f, 1.62f,  0.74f, -0.70f, .315f,  310.0f },
        { "scooter",      0.95f, 0.36f, 1.66f,  0.64f, -0.60f, .235f,  210.0f },
        { "courier",      0.92f, 0.31f, 1.82f,  0.53f, -0.51f, .34f,    98.0f },
        { "pedicab",      1.45f, 0.62f, 1.95f,  1.05f, -0.80f, .33f,   290.0f },
        { "carriage",     2.75f, 0.86f, 2.45f, -0.35f, -1.95f, .48f,  1150.0f } };
    return size[(int)k];
}
// The one that always bends: how far behind the middle of the tractor its kingpin is, the
// trailer from there to its axles, and how far the trailer's box reaches either way.
namespace wagon {
constexpr float kPin = -1.35f, kDrag = 7.15f, kTrailFore = 1.05f, kTrailAft = 9.35f, kTrailWide = 1.27f, kTrailHigh = 3.85f;
inline bool twoWheeler(WagonKind k) { return k == WagonKind::Motorcycle || k == WagonKind::Scooter || k == WagonKind::Courier; }
inline bool light(WagonKind k) { return (int)k >= (int)WagonKind::Motorcycle; }          // no cab round whoever drives
inline bool siren(WagonKind k) { return (int)k >= (int)WagonKind::FireEngine && (int)k <= (int)WagonKind::PoliceVan; }
// What a kind may pull: where the pin is on it, from there to the wheels behind, and the
// box round the thing. A tow truck's is a car, and only while it has one.
struct Hitch { float pin, drag, fore, aft, wide, high; };
inline Hitch hitch(WagonKind k) {
    if (k == WagonKind::Tow) return { -3.92f, 2.92f, 1.00f, 3.92f, .93f, 1.75f };
    return { kPin, kDrag, kTrailFore, kTrailAft, kTrailWide, kTrailHigh };
}
inline bool trailer(WagonKind k) { return k == WagonKind::Artic || k == WagonKind::Tow; }
constexpr int kLooks = 3;                // liveries of one kind
}

enum class WagonMove : int {
    Fixed = 0,
    Steer, Roll,                         // wheels: the front ones turn both ways
    Fork,                                // handlebars and what hangs on them: steers only
    Drum,                                // about `axis` by the state's turn
    Hinge,                               // about `axis`, from..to radians by its work
    Slide,                               // along `axis`, from..to metres by its work
    Shutter,                             // a roller door: hung at the origin, shorter as it opens
    Ladder,                              // section 0, 1 or 2 (in `from`): turns, rises, runs out
    Upper, Lower,                        // the two halves of a leg, hip to foot
    Head, Brake, Left, Right,            // lamp glass, on when the state says so
    FlashA, FlashB,                      // by turns: beacons, a school bus's red lamps
    Aside                                // there only while the work goes on: a load, somebody beside it
};
struct WagonMount { Vec3 pos; bool flip = false; float phase = 0.0f; };      // flip: turned round, for the left side

// Somebody on it. The model has a figure of sticks and balls for far off; near by the game
// puts a real person in the same place (src/game/WagonRiders.h), who needs to know where.
struct WagonSitter {
    Vec3 hip, chest, head;               // the middle of the hip joints, between the shoulders, of the skull
    Vec3 hand[2], foot[2];               // left, right: the grip, the ankle
    int  hat = 0;                        // 0 hair, 1 crash helmet, 2 cycling helmet, 3 top hat, 4 hard hat
    int  part = 0;                       // 0 whoever drives; 1.. those who are driven, or the crew
    bool pedals = false, stands = false, steers = false;    // steers: the hands go round with the fork, whose axis is at `forkZ`
    float forkZ = 0.0f;
    Vec3 crank; float rise = 0.0f, reach = 0.0f, apart = 0.0f;       // as a leg's piece has them
};
enum class WagonStick : uint8_t { No = 0, Body, Hat, Legs };          // of that figure: what a real person takes the place of

struct WagonPiece {
    NyPart part;
    std::shared_ptr<const WagonSitter> who;                          // of a figure's body
    WagonStick stick = WagonStick::No;
    WagonMove move = WagonMove::Fixed;
    std::vector<WagonMount> at{ WagonMount() };
    Vec3  axis = Vec3(1, 0, 0);
    float from = 0.0f, to = 0.0f;
    // A leg: where its foot goes round (from the mount), how big a circle, how long the
    // two bones, which way the knee points, and whether the ground stops it.
    Vec3  foot;
    float rise = 0.0f, reach = 0.0f, bone1 = 0.4f, bone2 = 0.4f, knee = 1.0f;
    bool  ground = false;
    bool  behind = false;                // on the trailer
    bool  always = false;                // drawn far off as well: lamps
    bool  absent = false;                // Aside, the other way round: there while there is no work
};

struct WagonModel {
    std::vector<WagonPiece> pieces;
    NyPart whole, farTrailer;            // everything in one mesh, wheels and all
    size_t nearTris() const;
    size_t farTris() const;     // as drawn, every copy counted
};

struct WagonState {
    Vec3  pos;
    float yaw = 0.0f, pitch = 0.0f, lean = 0.0f;       // lean: to the right
    float spin = 0.0f, steer = 0.0f;     // radians; steer to the right
    float work = 0.0f;                   // 0..1: a hopper, a ladder, a door, a boom
    float turn = 0.0f;                   // radians: a drum, brushes, pedals, a horse's stride
    float clock = 0.0f;                  // seconds, for whatever flashes
    bool  brake = false, left = false, right = false, lamps = false, flash = false;
    Vec3  tpos;                          // the trailer's origin, under its kingpin
    float tyaw = 0.0f, tpitch = 0.0f;
};

// `look` 0..kLooks-1: another colour, another name on the side.
WagonModel makeWagon(WagonKind kind, int look = 0);
// Refuse waiting at the kerb for the lorry: 0, 1, 2 differ.
NyPart makeBagPile(int which);
// One transform a mount, appended to `out`; none when the piece is not to be seen now.
void poseWagon(const WagonPiece& piece, const WagonState& s, std::vector<Mat4>& out);
Mat4 wagonAt(const WagonState& s);
Mat4 wagonTrailerAt(const WagonState& s);
// Asked for every figure near by. True: somebody real is there now, and the sticks stay out of
// the picture. `hat` comes back as the place for what is on the head, or with `bare` for nothing.
struct WagonSeat { const WagonSitter& who; const WagonState& state; WagonKind kind; int look; uint32_t seed; float away; };
using WagonSomeone = std::function<bool(const WagonSeat& seat, Mat4& hat, bool& bare)>;
// The pieces of one wagon as poseWagon() has them, with people where there are any. add(i, transforms) once for each.
void poseWagonWith(const std::vector<const WagonPiece*>& pieces, const WagonState& s, WagonKind kind, int look, uint32_t seed, float away, const WagonSomeone& someone,
                   const std::function<void(size_t, const std::vector<Mat4>&)>& add);
// Is the first or the second of a pair of flashing lamps on? 0 neither.
inline int wagonFlash(float clock) {
    // Three quick ones on one side, three on the other.
    const int beat = (int)(std::fmod(clock, .84f) / .07f);
    return beat == 0 || beat == 2 || beat == 4 ? 1 : beat == 6 || beat == 8 || beat == 10 ? 2 : 0;
}

} // namespace pm
