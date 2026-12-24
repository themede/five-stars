// =============================================================================
//  CarHit.h - a person and a car.
//
//  Being hit by a car is not one blow but a sequence, and every part of it is
//  the car's shape: the bumper takes the legs out from under a body whose
//  weight stays where it was, the body lies down on to the bonnet, a tenth of
//  a second later the shoulder and the head arrive at the bonnet or the
//  windscreen, and then either the car brakes and the person goes off the
//  front of it at about the speed it had, or it does not and they go over the
//  roof. Nothing of that is written down here as a motion. What is here:
//
//      CarSurface   where the outside of the car is and how it moves: the one
//                   thing this module asks of a car
//      CarBoxes     ... answered with a dozen boxes, for a car that is not
//                   simulated in detail
//      CarRam       puts that surface into the physics world as solid shapes
//                   that give, and hands the car back the momentum it lost
//      CarHit       the person: seeing it come, what the muscles do meanwhile,
//                   and who has the body afterwards
//
//  WHY THE SHAPES GIVE. A moving wall of infinite mass is the simplest car and
//  a bad one: a leg between it and a house is asked to be in two places, and
//  the solver answers with a body flung over the roofs. Every shape of the ram
//  has a mass of its own (a bumper skin, a bonnet panel) and hangs on the car
//  by a spring that never pulls harder than the metal is strong. So a hit has
//  the length and the force of a real one, a person pinned against a wall is
//  pressed with at most that force, and whatever the spring pushed is exactly
//  what the car is slowed by.
//
//  THE REAL SKIN. When a car has a skin that deforms (src/phys/CarHybrid), it
//  implements CarSurface over that skin instead of CarBoxes and nothing else
//  changes: see "Стык с обшивкой" in docs/body/hits.md.
//
//  Car frame: +Z forward, +X right, y = 0 on the road under it.
// =============================================================================
#pragma once
#include "ActiveBody.h"
#include "BalancePose.h"
#include "HitReact.h"
#include "../game/Pedestrian.h"          // VehicleSense: a car as the street knows it

namespace pm {

// ---------------------------------------------------------------------------
//  The car
// ---------------------------------------------------------------------------
enum class CarPart : uint8_t { Bumper, Bonnet, Windscreen, Roof, Side, Rear, Mirror, Count };
const char* carPartName(CarPart p);

// One solid piece of a car's outside, world space, this instant.
struct CarSkinShape {
    CarPart part = CarPart::Side;
    Vec3  c;                         // centre of a turned box
    Quat  q = Quat::identity();
    Vec3  half = Vec3(0.1f, 0.1f, 0.1f);
    Vec3  vel;                       // of the centre, m/s
    float mass = 40.0f;              // kg that moves when it is hit: the panel, not the car
    float stiff = 1.2e5f;            // N/m until it gives
    float force = 8000.0f;           // N at which it gives
    float friction = 0.35f;          // painted metal and glass are slippery
};

// All this module asks of a car. CarBoxes below answers it for a car that is
// a rail and a box; a car with a real skin answers it from the skin.
class CarSurface {
public:
    virtual ~CarSurface() = default;
    // After every physics step (1/240 s), for a car nothing else moves on.
    virtual void advance(float stepDt) { (void)stepDt; }
    // The shapes, always the same ones in the same order. Returns how many.
    virtual int  skin(CarSkinShape* out, int max) const = 0;
    virtual Vec3 spin() const = 0;                       // rad/s, world
    // What a body took out of shape `i` during the step, N s, world: the car
    // loses as much. `at` is where. For a skin that dents, this is the blow.
    virtual void took(int i, const Vec3& J, const Vec3& at) = 0;
};

// The outline of a car's side, metres and kilograms. The defaults are a hatchback.
struct CarBuild {
    float halfLength = 2.05f, halfWidth = 0.88f;
    float bumper = 0.48f;            // middle of the face that meets a leg
    float nose = 0.76f;              // front edge of the bonnet
    float cowl = 0.99f;              // where the windscreen starts
    float roof = 1.46f;
    float bonnetLen = 0.98f, screenLen = 0.74f;
    float mass = 1250.0f;
    bool  mirrors = true;
};
// The nearest thing to it that the street's own description of a car allows:
// a long car is a van with a higher nose, a wide one is heavier.
CarBuild carBuildOf(const VehicleSense& c);

class CarBoxes final : public CarSurface {
public:
    void set(const CarBuild& b);
    const CarBuild& build() const { return m_b; }
    // Once a frame, where the game has the car: `ground` is under its middle.
    // Between frames it carries on by itself, and small differences are drawn
    // out over a tenth of a second instead of jumping under a body.
    void place(const Vec3& ground, const Vec3& fwd, const Vec3& vel, float yawRate, bool jump = false);
    // The speed the car lost to bodies since the last call: take it off the
    // game's own car. A car on rails that ignores it simply never slows down.
    Vec3 takeLoss();
    // N s taken off it so far, and whether a mirror has been folded.
    float given() const { return m_given; }
    bool  mirrorFolded(int side) const { return m_fold[side] > 0.5f; }

    Vec3 pos() const { return m_pos; }
    Vec3 vel() const { return m_vel; }
    Vec3 fwd() const { return Vec3(std::sin(m_yaw), 0.0f, std::cos(m_yaw)); }
    Vec3 toWorld(const Vec3& local) const;

    void advance(float stepDt) override;
    int  skin(CarSkinShape* out, int max) const override;
    Vec3 spin() const override { return Vec3(0, m_yawRate, 0); }
    void took(int i, const Vec3& J, const Vec3& at) override;

private:
    CarBuild m_b;
    Vec3  m_pos, m_vel, m_loss, m_err;
    float m_yaw = 0.0f, m_yawRate = 0.0f, m_yawErr = 0.0f, m_given = 0.0f;
    float m_fold[2] = { 0, 0 };
    float m_foldJ[2] = { 0, 0 };
    bool  m_placed = false;
};

// ---------------------------------------------------------------------------
//  The car in the physics
// ---------------------------------------------------------------------------
struct CarTouchState {
    bool    now = false;
    bool    ever = false;
    CarPart on = CarPart::Bumper;        // the first shape it met
    CarPart last = CarPart::Bumper;      // ... and the one it is on
    float   first = -1.0f;               // s since watch()
    float   closing = 0.0f;              // m/s it met it with, the last time
    int     hits = 0;                    // times it met the car anew
    float   J = 0.0f;                    // N s it took from the car in all
    Vec3    at;                          // world, last point
    Vec3    n;                           // out of the car
};

class CarRam final : public PhysStepHook {
public:
    static constexpr int kMaxShapes = 14;
    static constexpr int kMaxBodies = 4;
    static constexpr uint32_t kLayer = 1u << 29;
    // RigidBody::user of the shapes: kShapeUser - CarPart.
    static constexpr int kShapeUser = -7800;

    CarRam() = default;
    ~CarRam() override;
    CarRam(const CarRam&) = delete;
    CarRam& operator=(const CarRam&) = delete;

    void init(PhysWorld& world);         // makes its shapes once, parked
    void attach(CarSurface* car);        // null parks it again
    CarSurface* car() const { return m_car; }
    // Whose contacts with it are to be told. The body is forgotten by
    // unwatch(), or when there is no room for one more.
    void watch(ActiveBody* body);
    void unwatch(const ActiveBody* body);
    // [kPartCount] of them; null if it is not watched.
    const CarTouchState* touches(const ActiveBody* body) const;
    float sinceTouch(const ActiveBody* body) const;      // s since any part of it was on the car

    const CarSkinShape* shapes() const { return m_skin; }
    int   count() const { return m_n; }
    float pushing() const { return m_push; }             // N the car pushes with now
    // 0..1: a body has nowhere to go and the metal is giving round it.
    float pinned() const { return saturate(m_pinT / 0.12f); }
    float offset(int i) const { return length(m_off[i]); }   // m shape i is pushed in

    void beforeStep(float stepDt) override;
    void afterStep(float stepDt) override;

private:
    struct Watch {
        ActiveBody* body = nullptr;
        CarTouchState part[kPartCount];
        Vec3  v0[kPartCount], w0[kPartCount];
        float t = 0.0f, last = 99.0f;
    };
    void park();

    PhysWorld*  m_world = nullptr;
    CarSurface* m_car = nullptr;
    int   m_body[kMaxShapes] = {};
    CarSkinShape m_skin[kMaxShapes];
    Vec3  m_v0[kMaxShapes], m_F[kMaxShapes], m_off[kMaxShapes];
    float m_load[kMaxShapes] = {};       // s it stays on its spring after a touch
    int   m_n = 0;
    bool  m_live = false;
    float m_push = 0.0f, m_pinT = 0.0f;
    Watch m_watch[kMaxBodies];
};

// ---------------------------------------------------------------------------
//  The person
// ---------------------------------------------------------------------------
struct CarHitConfig {
    float shoveSpeed = 3.7f;             // m/s: up to here it is a shove, not a hit
    float takeAhead  = 0.05f;            // s before the bumper arrives the body turns physical
    float seeAhead   = 0.85f;            // s before it arrives somebody who looks does something
    float surprise   = 0.115f;           // s before somebody who did not see it does
    float freeTime   = 0.07f;            // s off the car before the next behaviour has the body
};

enum class CarHitKind : uint8_t { None, Shove, Clip, Hit };

class CarHit final : public BodyBehaviour {
public:
    void init(const HumanRig& rig, const Physique& phys, uint32_t seed = 1u);
    CarHitConfig cfg;

    // ---- while the gait still has the body ---------------------------------
    // Once a frame for the car that will be there first. True when the body
    // has to be taken over NOW: the bumper is about to be where a leg is.
    // `sees`: it is in front of them, or it hooted, or they looked round.
    bool watch(const VehicleSense& car, const Vec3& feet, const Vec3& vel, bool sees, float dt);
    // Hands out, weight back, off the ground if there is time: on top of the
    // finished gait pose, after HitReact::layer.
    void layer(float dt, Pose& pose);
    float braced() const { return m_brace; }     // 0..1
    float timeToContact() const { return m_ttc; }
    void  calm();                                // the car went by

    // ---- once the parts have it --------------------------------------------
    // Before begin(): what of the car is in the physics, and which body this is.
    void setContact(CarRam* ram, ActiveBody* body);
    BodyMode mode() const override { return BodyMode::Car; }
    void begin(const BodySense& s, const BodyEvent& why) override;
    // Car while the car has them; then Balance on their feet, Fall
    // or Air off it, Limp if there is nobody home.
    BodyMode update(const BodySense& s, float dt, BodyGoal& goal) override;

    // While Fall or Air has them: they came down on the car again (its roof, a
    // bonnet that caught up) and are staying there. Then the mode is Car once
    // more; go on with update(), without another begin().
    bool caughtAgain(const BodySense& s) const;

    CarHitKind kind() const { return m_kind; }
    float age() const { return m_t; }
    // What each part took, from the car and from the ground, for hitBlunt().
    HitImpactLog& impacts() { return m_log; }

private:
    float rnd01();
    Vec3  bodyFrame(const Vec3& world, float yaw) const;
    bool  shove(const BodySense& s, float dt, BodyGoal& goal);     // false: they went down
    void  hit(const BodySense& s, float dt, BodyGoal& goal);
    void  handsOnBonnet(const BodySense& s, BodyGoal& goal, float w);
    void  armTo(Pose& p, int side, const Vec3& dirBody, float elbow, float w) const;
    void  noteImpacts(const BodySense& s, float dt);

    const HumanRig* m_rig = nullptr;
    Physique m_phys;
    CarRam*  m_ram = nullptr;
    ActiveBody* m_body = nullptr;
    HitImpactLog m_log;
    uint32_t m_rng = 1;
    float m_k = 1.0f, m_arm = 1.0f, m_trunk = 1.0f;

    // before
    float m_ttc = 99.0f, m_brace = 0.0f, m_hop = 0.0f, m_hopT = -1.0f, m_seenT = 0.0f;
    bool  m_willHop = false, m_seen = false;
    Vec3  m_from = Vec3(0, 0, 1);        // from the person towards the car, flat
    float m_closing = 0.0f;
    // after
    CarHitKind m_kind = CarHitKind::None;
    float m_t = 0.0f, m_react = 0.0f, m_touchT = -1.0f, m_restT = 0.0f, m_over = 0.0f;
    Vec3  m_way = Vec3(0, 0, 1);         // where the car is going, flat
    float m_side = 1.0f, m_tuck = 0.5f, m_wild = 0.0f;
    bool  m_racing = false, m_aware = false;
    struct Blow { int hits = 0; float t = -1.0f, J0 = 0.0f, v = 0.0f; } m_blow[kPartCount];
    Pose  m_start;
    // being walked off by a slow one
    struct ShoveFoot { Vec3 at, from, to; float yaw = 0.0f, t = 1.0f, lift = 0.0f; } m_foot[2];
    BodyPoser m_poser;
    Vec3  m_plan, m_drift;
    float m_planV = 0.0f, m_front = 0.0f, m_hipY = 1.0f, m_yaw0 = 0.0f;
};

} // namespace pm
