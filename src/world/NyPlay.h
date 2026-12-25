// =============================================================================
//  NyPlay.h - what the player rides and plays with in New York.
//
//  Still things: Pier 19, between the timber pier and Pier 17 - a tavern with a
//  pool table, a dart board and an arcade cabinet, a one-wall handball court, a
//  float with a motor boat to hire, a landing pad for the sightseeing helicopter.
//
//  Moving things: the excursion boat and the helicopter, by a timetable
//  (NyPlayWays.h), and whatever the player holds or steers, as told by PlayScene.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "NyDetail.h"

namespace pm {
class RoadNet;

void buildNyPlay(const NewYork& city, const RoadNet& net, NyDetail& out);

// What the games and the player's boats put in the world this frame.
struct PlayScene {
    struct Boat { bool shown = false; Mat4 at; float wake = 0.0f; };   // wake 0..1
    Boat motor, rowing;
    float oarAngle[2] = { 0, 0 }, oarLift[2] = { 0, 0 };      // left, right: along the boat, and out of the water
    float wheel = 0.0f;                                       // the motor boat's, for the outboard, radians

    enum class Ball : int { Basket = 0, Hand };
    bool  ball = false;
    Ball  ballKind = Ball::Basket;
    Vec3  ballAt;
    float ballTurn = 0.0f;                                    // about the line it rolls or spins on
    Vec3  ballAxis{ 1, 0, 0 };
    // The nets of the court in use hang still or are thrown about by a ball going through.
    bool  net = false;
    Vec3  netAt;
    float netSwing = 0.0f;

    // A board on a table: 64 squares, a1 first. Codes: chess 1..6 pawn..king, black
    // negative; draughts 7 man and 8 king the same way.
    bool   board = false;
    Mat4   boardAt;                                           // the board's middle, +z away from the white player
    int8_t men[64] = {};

    bool  pool = false;
    std::vector<Vec3> poolBall;                               // x, z on the cloth and y = its number
    Vec3  cueTip, cueDir;                                     // on the cloth; no cue when cueDir is zero

    std::vector<Vec3> dart;                                   // on the board's face: x right, y up, metres

    bool  rod = false;
    Vec3  rodAt, rodTip, floatAt;                             // the hand, the tip, the float on the water
};

struct NyPlayMover : NyMover {
    virtual void show(const PlayScene& s) = 0;                // before update()
};
std::unique_ptr<NyPlayMover> makeNyPlay();

namespace nyplay {
constexpr float kPierZ = -355.4f, kPierHalf = 13.0f, kPierEnd = 902.0f, kDeckY = 1.2f;
// The tavern's inside.
constexpr float kBarX0 = 780.0f, kBarX1 = 798.0f, kBarZ0 = kPierZ + 2.4f, kBarZ1 = kPierZ + 12.4f;
const Vec3 kPool(788.0f, kDeckY + 0.80f, kPierZ + 7.0f);      // the middle of the cloth; long side along x
constexpr float kPoolL = 1.98f, kPoolW = 0.99f;               // the bed between the cushions' noses
const Vec3 kDarts(780.22f, kDeckY + 1.73f, kPierZ + 10.4f);   // the bull; the board looks to +x
const Vec3 kArcade(795.6f, kDeckY, kPierZ + 11.72f);          // the cabinet, looking to -z
// Handball: a wall standing at x, its face to -x, and the ground in front of it.
constexpr float kWallX = 826.0f, kWallZ = kPierZ - 8.2f, kWallHalf = 3.05f, kWallHigh = 4.9f, kWallCourt = 10.4f;
const Vec3 kMooring(853.0f, -0.35f, kPierZ - 21.3f);          // the motor boat's place, heading east
const Vec3 kRowPlace(-226.75f, 0.10f, 588.0f);                // the rowing boat's, off the boathouse's stage
const Vec3 kPad(886.0f, kDeckY + 0.03f, kPierZ);
constexpr float kPadHalf = 7.5f;
const Vec3 kTourGate(kPierEnd - 1.1f, kDeckY, kPierZ);

// The meshes, for the mover and for a look at them.
NyPart motorBoat();                                           // 6.2 m, waterline at y = 0
NyPart outboard();                                            // turns on its bracket
NyPart oar();
NyPart basketball();
NyPart handball();
NyPart hoopNet();                                             // hangs from the ring's middle
NyPart chessPiece(int kind, bool white);                      // 1..8 as in PlayScene::men
NyPart poolBall(int number);
NyPart cue();                                                 // the tip at the origin, the butt along -z
NyPart dart();                                                // the point at the origin, the flight along -z
NyPart rodPart();                                             // the grip at the origin, along +z, 2.4 m
NyPart fishFloat();
}
} // namespace pm
