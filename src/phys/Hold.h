// =============================================================================
//  Hold.h - picking a thing up, carrying it, setting it down, throwing it.
//
//  A hand is not a magnet. It is a force: so many newtons and no more, towards
//  where the thing should be. Everything else follows from the thing's own
//  weight. A ball stays where the eyes put it; a full crate hangs lower and
//  comes round late; what weighs more than two arms can lift stays on the
//  floor and is dragged by the side that was taken hold of. A thing that meets
//  a wall is pressed on it with those same newtons and no harder, is left
//  behind if its bearer walks on, and is let go of once it is out of reach.
//
//  A throw is the energy an arm has, given over the length of its swing: the
//  heavier the thing, the slower it leaves, and something in the way of the
//  swing takes it like anything else does.
//
//  The bearer feels the other end of it: reaction() is what the thing does to
//  them, and Pusher.h turns that into slower steps and heavier feet.
//
//  Each frame: aim() with where the eyes are and look, then PhysWorld::step().
// =============================================================================
#pragma once
#include "Prop.h"

namespace pm {

// An ordinary adult. Two hands lift about 370 to 400 N at the chest for a
// moment (Chaffin's static arm lift; 39 kg is also the most MIL-STD-1472 lets
// one man lift); a standing push or pull on a grippy floor is 200 to 300 N by
// the same standard's design figures, 400 for a strong heave.
struct HoldSpec {
    float force = 450.0f;           // N, everything two arms do at once
    float lift = 380.0f;            // N of weight that still comes off the floor
    float pull = 350.0f;            // N along the floor
    float torque = 40.0f;           // N m, turning it in the hands
    float stiffness = 1500.0f;      // N/m: 10 kg hangs 6.5 cm low, 30 kg 20
    float armMass = 3.5f;           // kg that moves with whatever is held
    float handSpeed = 4.0f;         // m/s, no faster towards where it belongs
    float reach = 1.8f;             // m from the eyes, to take hold
    float letGo = 0.9f;             // m behind where it should be
    float letGoTime = 0.25f;        // s of that
    float throwEnergy = 150.0f;     // J: a baseball at 19 m/s, a 7 kg shot at 6
    float throwMass = 0.7f;         // kg of arm that has to be thrown as well
    float throwStroke = 0.5f;       // m
};

enum class HoldState : uint8_t { Empty, Carry, Drag, PutDown, Throw };
// Why the hands are empty.
enum class HoldEnd : uint8_t { None, Dropped, SetDown, Thrown, OutOfReach, Gone };

class Hold : public PhysStepHook {
public:
    ~Hold() override { shutdown(); }
    void init(PropWorld& props, const HoldSpec& spec = HoldSpec());
    void shutdown();

    // Where the eyes are and look (dir: unit), once a frame, before the step.
    void aim(const Vec3& eye, const Vec3& dir, float frameDt);
    // The prop the eyes are on, within reach and not behind anything.
    PropHandle look(PhysRayHit* hit = nullptr) const;
    // Takes hold of that one. False if there is none.
    bool grab();
    bool grab(PropHandle h, const Vec3& at);
    void turn(float yaw, float pitch);      // rad, in the hands, about up and across
    void drop();                            // opens the hands
    void putDown();                         // lowers it, and lets go when it stands
    void throwIt(const Vec3& dir, float effort = 1.0f);     // effort 0..1 of the energy

    HoldState  state() const { return m_state; }
    HoldEnd    lastEnd() const { return m_end; }
    PropHandle prop() const { return m_prop; }
    PropHandle lastProp() const { return m_last; }          // the one let go of last
    int        body() const;                                // -1 = none
    // N the thing puts on its bearer, over the last step.
    Vec3 reaction() const { return m_reaction; }
    Vec3 target() const { return m_at; }                    // where it is meant to be
    // How fast a thing of this weight leaves the hand.
    float throwSpeed(float mass, float effort = 1.0f) const;

    void beforeStep(float dt) override;
    void afterStep(float) override {}

    HoldSpec spec;

private:
    void let(HoldEnd why);
    Vec3 goal() const;
    void carry(RigidBody& b, float dt);
    void drag(RigidBody& b, float dt);
    void swing(RigidBody& b, float dt);
    void turnTo(RigidBody& b, float dt);

    PropWorld* m_props = nullptr;
    HoldState  m_state = HoldState::Empty;
    HoldEnd    m_end = HoldEnd::None;
    PropHandle m_prop, m_last;
    Vec3  m_eye, m_dir = Vec3(0, 0, 1);
    Vec3  m_eyeVel;
    bool  m_aimed = false;
    float m_yaw = 0.0f;                     // the eyes' heading
    Quat  m_rel = Quat::identity();         // the body's turn, seen from that heading
    Vec3  m_grip;                           // where it was taken hold of, body axes
    float m_gripDist = 1.0f;
    float m_out = 0.0f;                     // m from the eyes to its middle
    Vec3  m_go, m_goVel;                    // where the eyes want it, moving through the frame
    float m_left = 0.0f;                    // s of the frame still to run
    Vec3  m_at, m_atVel;                    // the same, as smooth as a hand
    Vec3  m_throwDir;
    float m_throwV = 0.0f, m_throwT = 0.0f, m_throwFor = 0.0f;
    bool  m_swung = false;
    float m_lost = 0.0f;                    // s it has been out of reach
    float m_low = 0.0f;                     // m lowered so far, putting down
    float m_rest = 0.0f;                    // s it has stood
    Vec3  m_reaction;
};

} // namespace pm
