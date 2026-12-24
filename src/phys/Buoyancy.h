// =============================================================================
//  Buoyancy.h - what water does to a loose thing.
//
//  Nothing here knows what floats. The part of a thing that is under the
//  surface pushes water aside, and that water's weight pushes back at the
//  middle of that part. Which way up it ends, how deep it sits, how fast it
//  bobs and whether it goes down all follow from its shape and its weight.
//
//    The surface under a thing is a plane, laid through three points of the
//    water around it. Its shape is cut by that plane exactly: volume, middle,
//    the outline at the waterline, and the wet part of every face.
//
//    Faces that move into the water are pushed back by the square of their
//    speed. The outline at the waterline makes waves, and that is what brings
//    a bobbing thing to rest.
//
//    Water has to be moved out of the way, so a thing in water is heavier to
//    get going than the same thing in air: about two thirds of the water it
//    displaces goes along with it. Hitting the surface is this weight being
//    picked up at once; the energy lost in it is the splash.
//
//    A thing with air inside (PropDef::hollow) floats on it. If it has gaps
//    (PropDef::leak) the air is let out by the water coming in, and a steel
//    cabinet goes down in a minute rather than a second. The water inside runs
//    to whichever end is lower, so on its way down it lists.
//
//  The game says where the water is (WaterFn). On still water things go to
//  sleep like anywhere else; a sleeper is looked at twice a second, and wakes
//  when the surface under it has moved. What lies on the bed sleeps under any
//  waves until the water is down to it.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "Prop.h"

namespace pm {

struct WaterAt {
    float height = 0.0f;        // world y of the surface over this column
    Vec3  vel;                  // of the water at the surface; y = how fast the surface rises
    // How fast that dies away with depth, 1/m: 2 pi over the wave's length for
    // waves, which the bed never feels; 0 for a river, which moves all through.
    float fade = 0.0f;
};
// False = no water over (x, z). `t` is PhysWorld::timeNow(): several steps go
// into a frame, and waves that only move between frames shake what floats.
typedef bool (*WaterFn)(void* user, float x, float z, double t, WaterAt& out);

// Something went in.
struct WaterHit {
    PropHandle prop;
    Vec3  at;                   // on the surface
    float energy = 0.0f;        // J given to the water
    float speed = 0.0f;         // m/s it came in at
    float width = 0.0f;         // m, about how wide the hole is
};

class Buoyancy : public PhysStepHook {
public:
    ~Buoyancy() override { shutdown(); }
    // After PropWorld::init, and shut down before it.
    void init(PropWorld& props, WaterFn water, void* user);
    void shutdown();

    float density = 1025.0f;    // kg/m^3, sea; a river is 1000

    // Share of its outside volume under water, 0..1.
    float under(PropHandle h) const;
    // Entries since the last clearHits(), at most 64 of them.
    const std::vector<WaterHit>& hits() const { return m_hits; }
    void clearHits() { m_hits.clear(); }

    void beforeStep(float dt) override;
    void afterStep(float) override {}

private:
    // A convex piece of a thing, as faces to cut.
    struct Face { int first = 0, count = 0; bool split = false; };
    struct Shape {
        bool  ball = false;
        bool  round = false;            // about its Y: which side is up makes no difference
        Vec3  c;                        // body axes
        Quat  q = Quat::identity();
        float r = 0.0f;                 // ball
        float volume = 0.0f;            // m^3
        float share = 1.0f;             // of that volume that keeps water out
        std::vector<Vec3> v;            // about c
        std::vector<int>  idx;
        std::vector<Face> faces;
    };
    struct Type {
        std::vector<Shape> shapes;
        float volume = 0.0f;            // m^3, of all of them
        float room = 0.0f;              // m^3 of air water could take the place of
        float leak = 0.0f;              // m^2
        float skin = 0.0f;              // m^2 of outside
        Vec3  half;                     // body axes, half the size of the whole
        float reach = 0.0f;             // m, its farthest point from the body's middle
    };
    struct State {
        uint32_t gen = 0;
        float left = 0.0f;              // s to the next look at the water
        bool  known = false;             // a surface is known
        bool  slept = false;             // was asleep when last looked at
        bool  sunk = false;              // all of it under
        float felt = 1.0f;               // share of the waves' motion left at its depth
        // The plane: height over (ox, oz) and slopes, and how they change.
        float ox = 0.0f, oz = 0.0f, h = 0.0f, gx = 0.0f, gz = 0.0f;
        float dh = 0.0f, dgx = 0.0f, dgz = 0.0f;
        Vec3  u, du;                    // the water's velocity
        float sub = 0.0f;               // m^3 under water
        float dryInvMass = 0.0f;        // the body's own, before any water
        Vec3  dryInvI;
        bool  heavy = false;            // its body has water in its mass
        float slam = 0.0f, slamT = 0.0f, slamV = 0.0f;
        Vec3  slamAt;
        float quiet = 0.0f;             // s since its last splash
        Vec3  F, T;                     // held over two steps
        float pool = 0.0f;              // m over its middle, the water that stands inside it
    };
    struct Cut;                         // what a plane makes of a thing

    const Type& typeOf(int type, PropHandle h);
    bool look(const RigidBody& b, const Type& t, State& s, float ahead);
    static void addShape(Type& t, const PropShape& s, const Vec3& at, const Quat& q, float share);
    void cutShape(const Shape& s, const RigidBody& b, const Vec3& x, const Quat& q, const State& st, Cut& c) const;
    bool moved(const RigidBody& b, State& s, float r);
    void overWater(PropHandle h, RigidBody& b, const Type& t, State& s, float dt);
    void act(PropHandle h, RigidBody& b, const Type& t, State& s, float dt);
    Vec3 insideAt(const Type& t, const RigidBody& b, const Vec3& x, const Quat& q, float share, State& s) const;
    void setMass(RigidBody& b, const Type& t, State& s, PropWorld::Wet& wet, float added) const;

    PropWorld* m_props = nullptr;
    WaterFn    m_water = nullptr;
    void*      m_user = nullptr;
    std::vector<std::unique_ptr<Type>> m_types;
    std::vector<State>    m_state;      // by prop slot
    std::vector<WaterHit> m_hits;
    int m_step = 0;
};

} // namespace pm
