// =============================================================================
//  StandOn.h - what the player can stand on besides the ground.
//
//  LooseWorld knows the lids of crates and of wreckage. A bench, a planter, a
//  low wall and a car were walls and nothing else: a body that got on top of one
//  dropped through it. Here they are floors as well, with the same Support the
//  crates give, so whoever asks does not care which it is:
//
//    * a static box is a floor from above, flat, up to its edge;
//    * a car is a floor in the shape of its own model - bonnet, windscreen,
//      roof, boot - and it takes the body along when it moves;
//    * a crate is LooseWorld's, asked through here.
//
//  boxes() is the same world as Vault asks for it: the near things, the cars as
//  one box for every flat part. Only things the crowd is not pushed off count:
//  Crowd::pushOutOfWorld holds a body on a box lower than kTallest.
//
//  Units: metres, seconds, radians.
// =============================================================================
#pragma once
#include <vector>
#include "../anim/Vault.h"
#include "../vehicle/Drivetrain.h"
#include "Objects.h"

namespace pm {

// The top of a car along it, out of the triangles that are drawn.
struct CarTop {
    static constexpr int kN = 48;
    struct Flat { float z0 = 0, z1 = 0, half = 0; };    // from tail to nose
    float z0 = 0.0f, z1 = 1.0f;     // tail and nose, from the centre of mass
    float h[kN] = {};               // above the road, 0 = nothing there
    float half[kN] = {};            // and that high as far as this from the middle
    std::vector<Flat> flat;         // bonnet, roof, boot or bed

    bool at(float x, float z, float& y, float& slope) const;
    void build(CarKind kind);
    static const CarTop& of(CarKind kind);      // built once
};

class StandOn {
public:
    static constexpr float kTallest = Obstacle::kFloorMax;
    static constexpr float kStep = 0.13f;       // feet this far under a top are still on it

    struct Support : LooseWorld::Support {
        int car = -1;               // the number it was given in car()
        int box = -1;               // or the obstacle it is
    };

    // Every frame: what is round the body, and then the cars.
    void begin(const std::vector<Obstacle>* obstacles, const LooseWorld* loose, const Vec3& feet);
    // `at` is on the road under its centre of mass.
    void car(int id, CarKind kind, const Vec3& at, const Vec3& fwd, const Vec3& vel, float yawRate);
    // On to a car only while it stands (that is Vault's list, not the floor).
    float carSpeedMax = 1.2f;       // m/s

    const std::vector<VaultBox>& boxes() const { return m_boxes; }
    // The first so many of them stand along the axes; the cars come after.
    int square() const { return m_square; }
    // How fast the thing with this VaultBox::id moves at a point.
    Vec3 velocityOf(int id, const Vec3& at) const;
    static int carOf(int id) { return id <= -2 ? -2 - id : -1; }
    static int idOfCar(int car) { return -2 - car; }

    // The highest top here that is not over his head: at a step's height over
    // the feet or lower.
    bool lidAt(float x, float z, Support& out) const;
    // The same for the feet: what holds them, or will when they come down.
    bool groundAt(const Vec3& feet, Support& out) const;

    // He walks off the edge of a low thing: a leg reaches down from it, and the
    // body stays up there until the side of the thing is behind it.
    bool overEdge(const Vec3& feet, float radius, float ground, Support& out) const;

    // He has come over an edge and is on his way down beside it: how far out he
    // has to be for the side not to push him. Zero when he is clear.
    Vec3 offEdge(const Vec3& feet, float radius) const;

private:
    struct Car { int id; const CarTop* top; Vec3 at, fwd, side, vel; float yawRate; };
    Vec3 carVel(const Car& c, const Vec3& at) const;

    const std::vector<Obstacle>* m_obs = nullptr;
    const LooseWorld* m_loose = nullptr;
    Vec3 m_feet;
    std::vector<int> m_near;        // static boxes with a top to stand on
    std::vector<Car> m_cars;
    std::vector<VaultBox> m_boxes;
    int m_square = 0;
};

} // namespace pm
