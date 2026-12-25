// =============================================================================
//  NyAnimals.h - the small animals of the town, as models with moving limbs.
//
//  An animal is a trunk and a handful of pieces hung on it: head, tail, the wings
//  in two lengths, legs in two lengths with a foot. src/game/CityAnimals says how
//  an animal holds itself (AnimalPose); placeAnimal() turns that into transforms.
//
//  Legs are never posed: a pose says where the feet are and the legs are bent to
//  reach them, so what stands on the ground stands there.
//
//  A piece is one draw however many animals have it, so a flock of sixty costs what
//  one pigeon costs, and there is no second mesh for far off.
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {

enum class AnimalKind : int { Pigeon = 0, Gull, Sparrow, Duck, Hawk, Dog, Cat, Rat, Squirrel, Count };
constexpr int kAnimalKinds = (int)AnimalKind::Count;
constexpr int kAnimalLooks = 4;
int animalLooks(AnimalKind k);                  // how many coats it comes in
inline bool isBird(AnimalKind k) { return k <= AnimalKind::Hawk; }

enum class AnimalPart : int { Body = 0, Head, Tail, WingInL, WingInR, WingOutL, WingOutR, Folded, Thigh, Shank, HindThigh, HindShank, Foot, Count };
constexpr int kAnimalParts = (int)AnimalPart::Count;

// What lies about where animals are.
enum class AnimalThing : int { Crumbs = 0, Lead, Hole, Bowl, Count };        // Lead: stretched

// The measures the pose and the behaviour both need, metres.
struct AnimalShape {
    float stand = 0.1f;            // the trunk's origin over the ground
    float length = 0.3f, wide = 0.1f, high = 0.2f;       // what it takes up
    Vec3  neck, tail, shoulder;    // where head, tail and right wing are hung
    Vec3  hip[2];                  // right fore and right hind (a bird: hip[0] only)
    Vec3  foot[2];                 // where those feet stand, from the trunk over the ground; y 0
    float thigh[2] = { .1f, .1f }, shank[2] = { .1f, .1f };
    float wingIn = 0, wingOut = 0; // lengths
    float ankle = 0.0f;            // the leg ends this high over the sole
    float pitch = 0.0f;            // how a bird holds itself standing
    float walk = 0.5f, run = 2.0f; // m/s
    float sight = 90.0f;           // m: not drawn from further off
    float fly = 0.0f, climb = 0.0f, accel = 0.0f, flap = 0.0f;       // m/s, m/s, m/s2, beats a second
};
const AnimalShape& animalShape(AnimalKind k, int look);

struct AnimalPose {
    AnimalKind kind = AnimalKind::Pigeon;
    int   look = 0;
    Mat4  body;                    // the trunk in the world, scale and all
    float headYaw = 0, headPitch = 0, headRoll = 0;      // against the trunk; positive: up
    float headOut = 0;             // thrust forward, m: a pigeon at a walk
    float tailYaw = 0, tailPitch = 0;
    float spread = 0;              // 0 wings folded .. 1 out
    float wing = 0, tip = 0;       // how high the inner and the outer half are lifted, radians
    float sweep = 0;               // the outer half swept back
    bool  legs = true;
    Vec3  foot[4];                 // soles, world: right, left (fore), right, left (hind)
    float footYaw = 0;
    float scale = 1.0f;
    Vec3  up = Vec3(0, 1, 0);      // away from what the feet stand on
};

class NyAnimals : public NyMover {
public:
    NyAnimals();
    void clear() { for (NyModel& m : models) m.at.clear(); }
    void add(const AnimalPose& p);
    void add(AnimalThing t, const Mat4& at) { models[(size_t)(m_things + (int)t)].at.push_back(at); }
    void update(double, float, const Vec3&) override {}
    int  model(AnimalKind k, int look, AnimalPart p) const { return m_of[(int)k][look % kAnimalLooks][(int)p]; }
private:
    int m_of[kAnimalKinds][kAnimalLooks][kAnimalParts];
    int m_things = 0;
};

// The joint between two lengths from a to b, bent towards `to`; b is stretched to when it is too far.
Vec3 animalKnee(const Vec3& a, const Vec3& b, float l0, float l1, const Vec3& to);

namespace nyanimal {
// A skin round a line of rings: what every trunk, head and tail is made of. Smooth.
struct Ring { Vec3 c; float rx, ry; Vec3 back, belly; };
void loft(SimpleMeshData& m, const std::vector<Ring>& r, int sides);
void smooth(SimpleMeshData& m, size_t from);        // one normal for the corners that meet
typedef std::vector<NyPart> Pieces;                 // kAnimalParts of them, empty ones not there
void buildBird(AnimalKind k, int look, Pieces& out);        // NyAnimalsBirds.cpp
void buildBeast(AnimalKind k, int look, Pieces& out);       // NyAnimalsBeasts.cpp
AnimalShape birdShape(AnimalKind k, int look);
AnimalShape beastShape(AnimalKind k, int look);
}
} // namespace pm
