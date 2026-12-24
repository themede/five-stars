// =============================================================================
//  HoodSlide.h - over the bonnet of a car without going round it.
//
//  A jump that is not high enough on purpose: the legs go over first, the hip
//  comes down on the metal, the hand of the same side beside it, and the speed
//  of the run carries the body across. Then the feet find the road and it goes
//  on running.
//
//  The bonnet is a box with a height, turned any way and moving. The body's
//  own way across is laid in the bonnet's frame, so while it lies there the
//  car carries it, and it leaves with the car's speed added to its own. What
//  is asked of the geometry and not of keys: how high the hips ride (the body
//  lies on the metal with its own outside), when the feet have to be over the
//  edge, and where the first foot can reach the road.
//
//  A car that goes too fast, or brakes or starts under the body, is not slid
//  over: end() says Thrown and the physics has the body from there.
//
//  Units: metres, seconds, radians, left-handed, Y up, left is -X.
// =============================================================================
#pragma once
#include "Dive.h"

namespace pm {

struct Bonnet {
    Vec3  centre;                    // of the box, world
    Vec3  half;                      // x across the car, y up, z along it
    float yaw = 0.0f;                // of the car
    Vec3  vel;                       // m/s, world
    float top() const { return centre.y + half.y; }
};

struct BonnetOffer {
    bool  ok = false;
    Vec3  dir;                       // the way across, flat, unit
    float enter = 0.0f, leave = 0.0f;// from the feet along dir to the two edges
    float height = 0.0f;             // of the metal above the ground
    float ground = 0.0f;             // the road on this side
};

struct HoodConfig {
    float minSpeed   = 2.4f;         // m/s towards it: slower there is nothing to slide with
    float carSpeed   = 4.5f;         // m/s: a faster car is not an obstacle but an accident
    float maxAcross  = 2.60f;        // m of metal
    float maxHeight  = 0.62f;        // of stature
    float minHeight  = 0.34f;
    float minAlign   = 0.60f;        // of the way across against the way it runs
    float friction   = 0.55f;        // of cloth on paint, times g while the hip is down
};

BonnetOffer findBonnet(const Vec3& feet, const Vec3& vel, float groundY, const HumanRig& rig,
                       const Bonnet& b, const AcroWorld& w, const HoodConfig& cfg = HoodConfig());

enum class HoodStage : uint8_t { None, Run, Flight, Slide, Off, Land };
enum class HoodEnd : uint8_t { None, Running, Thrown };
const char* hoodStageName(HoodStage s);

class HoodSlide {
public:
    void init(const HumanRig* rig, const Physique& phys);
    void reset();
    bool begin(const BonnetOffer& o, const Bonnet& b, const Pose& pose, const Vec3& vel);
    // `b` is the bonnet as it is this frame.
    void update(float dt, const Bonnet& b, const AcroWorld& w, Pose& out);
    void cancel() { m_stage = HoodStage::None; }

    bool      active() const { return m_stage != HoodStage::None; }
    HoodStage stage() const { return m_stage; }
    HoodEnd   end() const { return m_end; }
    bool      consumeFinished() { const bool f = m_finished; m_finished = false; return f; }
    Vec3      velocity() const { return m_vel; }
    Vec3      feet() const { return m_feet; }
    float     yaw() const { return m_yaw; }
    float     total() const { return m_T[kEvents - 1]; }
    int       side() const { return m_side; }        // the hip and the hand that go down

    HoodConfig cfg;

private:
    enum { kEvents = 7 };            // start, off the ground, hip on, half way, hip off, foot down, up
    Vec3  frameAt(float s, float y) const;           // a point of the way, world
    void  shapeAt(float t, float lie, Pose& p) const;
    float lieOn(float t);                            // hips above the metal, lying on it
    float along(float t) const;
    float speedAt(float t) const;
    float key(const float* v, float t) const { return acro::track(m_T, v, kEvents, t); }
    void  finish(HoodEnd e) { m_stage = HoodStage::None; m_end = e; m_finished = true; }

    const HumanRig* m_rig = nullptr;
    Physique  m_phys;
    BodyShape m_shape;
    Pose      m_from, m_work;
    float     m_k = 1, m_hipUp = 0.93f, m_ankle = 0.08f, m_ball = 0.12f;
    HoodStage m_stage = HoodStage::None;
    HoodEnd   m_end = HoodEnd::None;
    bool      m_finished = false;
    BonnetOffer m_o;
    int       m_side = 0;
    float     m_t = 0.0f;
    float     m_T[kEvents] = {}, m_V[kEvents] = {};
    float     m_s0 = 0, m_x0 = 0, m_vx0 = 0, m_y0 = 0, m_vy0 = 0, m_yOff = 0, m_vyOff = 0, m_yOn = 0, m_yLeave = 0, m_yLand = 0;
    Vec3      m_org;                 // where the way starts, moved along with the car
    Vec3      m_right;
    float     m_yaw0 = 0.0f, m_yaw = 0.0f;
    Vec3      m_push, m_plant;       // the foot that pushes, the foot that lands
    bool      m_planted = false;
    float     m_road = 0.0f;
    Vec3      m_carVel, m_vel, m_hipWas, m_feet;
    float     m_jolt = 0.0f;
    bool      m_haveHip = false;
};

} // namespace pm
