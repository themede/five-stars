// =============================================================================
//  CrashCar.h - the player's car as the crash engine has it, for CarPlay.
//
//  CarPlay is what the game talks to: the seat, the door, the dash, the lamps.
//  With -newcar the car behind it is this one: a CarHybrid with its CarParts in
//  a PhysWorld of its own, drawn by a CrashShell. The handling is the same
//  chassis on the same steps; what is new is what happens when it hits.
//
//  The physics' static world is a copy of the game's own collision list (the
//  boxes CarPlay::setBlocks gets, index for index), brought up to date every
//  frame: what the game buries, moves or stands up again does so here. A thin
//  upright box is a post and becomes round. Traffic is solid moving boxes.
//  What the game says gives way (IBarrier: fences, crates) is asked for just
//  before the car reaches it, as the old chassis asked.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../damage/Debris.h"
#include "../phys/CarHybrid.h"
#include "../phys/CarParts.h"
#include "CarBody.h"
#include "CrashShell.h"
#include "VehicleSkin.h"

namespace pm {

class Ground;

class CrashCar {
public:
    ~CrashCar() { release(); }

    Vehicle& car() { return m_hybrid.car; }
    const Vehicle& car() const { return m_hybrid.car; }

    // A vehicle to drive, whole, standing there: by its name (a file in
    // <assets>/vehicles before the catalogue, vehicleNamed), or with an empty
    // name the one that is `kind`. False, and why in `err`, if there is none by
    // that name or it has no steering wheel. `gfx` may be null (tests).
    bool make(Renderer* gfx, const std::string& name, CarKind kind, std::string& err, const Vec3& paint, const std::string& assets, const Vec3& ground, float yaw);
    void paint(Renderer* gfx, const Vec3& rgb);
    void place(const Vec3& ground, float yaw) { m_hybrid.place(ground, yaw); }
    void repair();
    void release();

    void setGround(const Ground* g);
    void setBlocks(const std::vector<SolidBox>* b) { m_blocks = b; }
    void setBarriers(IBarrier* b) { m_barriers = b; }
    // Where the solid moving things are now and how fast they go.
    void setMovers(const MovingHull* hulls, int count);

    // A frame: at most eight outer steps, each a 240th of a second or less, so
    // below 30 fps the car runs slow rather than wild.
    void update(float dt, const CarInput& in);
    void upload(Renderer& gfx) { m_view.upload(gfx); }
    void draw(Renderer& gfx, bool shadow) const { m_view.draw(gfx, Vec3(1, 1, 1), shadow); }

    // What it ran into in the last frame, for whoever hears it.
    const std::vector<BodyImpact>& impacts() const { return m_impacts; }

    // N s at a point. `radius` above zero: metal within it takes what it can
    // of the push before the rest of the car does, and is dented by it.
    void push(const Vec3& j, const Vec3& at, float radius = 0.0f);
    void bullet(const Vec3& at, const Vec3& dir, float energy);
    void blast(const Vec3& centre, float energy, float radius);

    void lights(bool on, bool brake) { m_view.lights(on, brake); }
    // Where a lamp is now and which way it looks; false if it gives no light.
    bool lamp(bool head, bool left, Vec3& at, Vec3& dir) const;
    // The driver's hand on a front door: radians open.
    void door(bool left, float angle);
    // What a hand and a foot need of a front door, body space, shut. False: this
    // vehicle has no door there that turns on a hinge.
    bool doorway(bool left, CarBody::CityDoor& out, Vec3& hinge, Vec3& axis, float& open) const;
    // The rim, turned from upright and square to the car.
    void rim(const Quat& q);
    // The middle of the rim and what is over the driver's head, car space.
    Vec3 rimAt() const;
    float rimRadius() const;
    float roof() const { return m_hybrid.def.height - m_hybrid.def.totalCg().y; }
    bool doorOff(bool left) const;
    float severity() const { return m_severity; }   // 0 whole .. 1 a wreck

    float physicsMs() const { return m_physMs; }
    float shellMs() const { return m_shellMs; }
    const CarHybrid& hybrid() const { return m_hybrid; }
    const VehicleShell& shell() const { return m_view.shell; }
    const CarParts& parts() const { return m_parts; }
    const PhysWorld& world() const { return m_world; }

private:
    void syncBlocks();
    void askBarriers(float dt);
    void judge();

    StaticWorld m_static;
    PhysWorld   m_world;
    CarHybrid   m_hybrid;
    CarParts    m_parts;
    CrashShell  m_view;
    VehicleSkins m_skins;
    bool m_struck = false;                // its nodes have been given speeds of their own since the last step
    bool m_up = false;                    // the world has been started
    const std::vector<SolidBox>* m_blocks = nullptr;
    std::vector<SolidBox> m_seen;         // as the static world has them
    std::vector<int> m_shape;             // which shape each is there
    IBarrier* m_barriers = nullptr;
    std::vector<int> m_near;
    std::vector<int> m_movers;            // rigid bodies
    std::vector<BodyImpact> m_impacts;
    float m_severity = 0.0f;
    float m_physMs = 0.0f, m_shellMs = 0.0f;
};

} // namespace pm
