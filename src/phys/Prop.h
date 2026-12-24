// =============================================================================
//  Prop.h - loose things in the world: a crate, a ball, a barrel, a cabinet.
//
//  A PropDef says what a thing is; spawn() puts one into the physics world as
//  a rigid body whose weight, grip and bounce come from what it is made of.
//  The game keeps the HANDLE it gets back. A handle outlives its thing
//  safely: once the thing is taken out, the handle finds nothing, even after
//  the slot has gone to another one.
//
//  Two sets of axes. A prop is modelled in its own (y = 0 is what it stands
//  on); a body turns about its middle. For a thing of several pieces that is
//  still the middle of the box round it, not its centre of mass (PropMass::com):
//  a hammer spins about its handle until bodies take many shapes. pos() /
//  rot() / matrix() are the model's, and are what to draw with and to save.
//
//  The physics runs at 240 steps a second whatever the screen does, so a
//  frame ends part way between two steps. matrix(h, world.alpha()) is the
//  pose at that moment; drawn at the last step instead, a thing sliding by at
//  144 frames a second moves one step in some frames and two in others.
//
//  The air is in here too: a carton blown off a table is stopped by it within
//  a few metres, and an anvil never notices.
//
//  propBody() is the one place that turns a description into a body.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "PropDef.h"
#include "World.h"

namespace pm {

struct PropHandle {
    int      index = -1;
    uint32_t gen = 0;
    bool operator==(const PropHandle& o) const { return index == o.index && gen == o.gen; }
    bool operator!=(const PropHandle& o) const { return !(*this == o); }
};

// Weight and size of a described thing, worked out once.
struct PropMass {
    float mass = 0.0f;          // kg
    Vec3  com;                  // centre of mass, prop axes
    Vec3  lo, hi;               // bounds, prop axes
    float outside = 0.0f;       // m^3, the volume of the shape the body gets
    float solid = 0.0f;         // m^3 of the stuff itself
    Vec3  face;                 // m^2 the air meets, along each of the prop's axes
    float airDrag = 1.05f;      // its drag coefficient: a ball 0.47, a box 1.05
    PhysMat material = PhysMat::Default;    // of the heaviest piece: what is heard and felt
};
PropMass propMass(const PropDef& def);

// The body of a described thing with its model axes at pos / rot, not yet in
// a RigidSet. `modelAt`, `modelQ`: the model's axes in the body's.
bool propBody(const PropDef& def, const PropMass& m, const Vec3& pos, const Quat& rot, RigidBody& out,
              Vec3& modelAt, Quat& modelQ);
// How much of its material's bounce a thing keeps: all of it as a ball, less
// as a box, which lands on one corner after another, and least nailed together.
float propBounce(const PropDef& def);

// Everything a save needs to put a thing back as it was.
struct PropState {
    std::string type;           // PropDef::name
    int   user = -1;
    Vec3  pos;                  // model axes
    Quat  rot = Quat::identity();
    Vec3  vel, spin;            // of the body's middle
    float water = 0.0f;         // m^3 it has taken on (Buoyancy.h)
    bool  asleep = false;
    bool  hasHome = false;      // where reset() puts it, if the line says
    Vec3  home;
    Quat  homeRot = Quat::identity();
};
// One line of text and back; false if the line is not one.
std::string writePropState(const PropState& s);
bool readPropState(const std::string& line, PropState& s);

class PropWorld : public PhysStepHook {
public:
    ~PropWorld() override { shutdown(); }
    void init(PhysWorld& world);
    void shutdown();                        // every prop leaves with it
    PhysWorld& phys() { return *m_world; }
    const PhysWorld& phys() const { return *m_world; }

    // Kinds of thing. The same name again replaces nothing: it returns the first.
    int  define(const PropDef& def);
    int  findType(const std::string& name) const;       // -1 = no such thing
    const PropDef& def(int type) const { return m_types[(size_t)type]->def; }
    const PropMass& massOf(int type) const { return m_types[(size_t)type]->mass; }

    // `user` is the game's own number for it. Where it is put is also where
    // reset() puts it back.
    PropHandle spawn(int type, const Vec3& pos, const Quat& rot = Quat::identity(), int user = -1);
    PropHandle spawn(const PropDef& def, const Vec3& pos, const Quat& rot = Quat::identity(), int user = -1) {
        return spawn(define(def), pos, rot, user);
    }
    void remove(PropHandle h);
    bool alive(PropHandle h) const {
        return h.index >= 0 && h.index < (int)m_items.size() && m_items[(size_t)h.index].gen == h.gen &&
               m_items[(size_t)h.index].body >= 0;
    }
    int  count() const { return m_live; }
    int  slots() const { return (int)m_items.size(); }
    PropHandle at(int slot) const;                      // for going through all of them
    PropHandle ofBody(int body) const;                  // whose body that is

    void reset();                                       // all back to where they were spawned, at rest
    void reset(PropHandle h);

    // Of a live handle.
    int  body(PropHandle h) const { return m_items[(size_t)h.index].body; }
    int  type(PropHandle h) const { return m_items[(size_t)h.index].type; }
    int  user(PropHandle h) const { return m_items[(size_t)h.index].user; }
    float mass(PropHandle h) const { return massOf(type(h)).mass; }     // dry, without the water round it
    PhysMat material(PropHandle h) const { return massOf(type(h)).material; }
    Vec3 pos(PropHandle h) const;
    Quat rot(PropHandle h) const;
    Mat4 matrix(PropHandle h, float alpha = 1.0f) const;
    void place(PropHandle h, const Vec3& pos, const Quat& rot);     // moved by the game, not by physics
    // A blow at a point: a round, a boot. Wakes it.
    void hit(PropHandle h, const Vec3& impulse, const Vec3& at);

    PropState state(PropHandle h) const;
    void setState(PropHandle h, const PropState& s);
    // All of them, a line each; reading replaces what is there. A line whose
    // kind of thing is not defined is skipped and named in `missing`.
    std::string write() const;
    bool read(const std::string& text, std::string* missing = nullptr);

    // Water inside, and the water that moves with it: kept here so that a
    // save, a carry and the water itself see one number (Buoyancy.cpp).
    struct Wet { float inside = 0.0f; float added = 0.0f; };
    Wet& wet(PropHandle h) { return m_items[(size_t)h.index].wet; }
    const Wet& wet(PropHandle h) const { return m_items[(size_t)h.index].wet; }

    float airDensity = 1.2f;                // kg/m^3; 0 = none

    void beforeStep(float dt) override;
    void afterStep(float) override {}

private:
    struct Type { PropDef def; PropMass mass; };
    struct Item {
        int      body = -1;
        int      type = -1;
        int      user = -1;
        uint32_t gen = 1;
        Vec3     homePos;
        Quat     homeRot = Quat::identity();
        Vec3     modelAt;                   // the model's axes in the body's
        Quat     modelQ = Quat::identity();
        int      homeGroup = -1;            // the RigidSet group its body went into
        Vec3     px;                        // the body's pose before the last step
        Quat     pq = Quat::identity();
        Wet      wet;
    };
    void toBody(const Item& it, const Vec3& pos, const Quat& rot, Vec3& x, Quat& q) const;

    PhysWorld* m_world = nullptr;
    std::vector<std::unique_ptr<Type>> m_types;
    std::vector<Item> m_items;
    std::vector<int>  m_free;
    std::vector<int>  m_ofBody;             // by body: slot, -1 = not a prop
    int m_live = 0;
};

// ---------------------------------------------------------------- a ray ----
// What a straight line meets first, moving things and the scenery alike.
struct PhysRayHit {
    float   t = 1.0f;                       // along from -> to, 0..1
    Vec3    point, normal = Vec3(0, 1, 0);
    int     body = -1;                      // a rigid body, or
    int     shape = -2;                     // a static shape, -1 = the ground
    uint8_t material = 0;
};
// `skip`: a body it goes through (the one in your hands).
bool physRay(const PhysWorld& world, const Vec3& from, const Vec3& to, PhysRayHit& out, int skip = -1);
bool physRayStatic(const StaticWorld& world, const Vec3& from, const Vec3& to, PhysRayHit& out);
// The same against shapes already picked out, and the ground.
bool physRayShapes(const StaticWorld& world, const std::vector<int>& shapes, const Vec3& from, const Vec3& to, PhysRayHit& out);
bool physRayBody(const RigidBody& b, const Vec3& from, const Vec3& to, float& t, Vec3& normal);

} // namespace pm
