// =============================================================================
//  WetGear.h - what people hold over themselves in the rain, and what runs off
//  them. Drawing, and the glue between WetBody.h and the world.
//
//  An umbrella goes by the hand that holds it: Crowd raises the arm, this finds
//  the hand and hangs the umbrella on it, open as far as the arm is up. After
//  the rain it is carried furled for half a minute and then put away.
//
//  canopies() says where the open ones are this frame, for whoever makes water
//  run off their edges.
// =============================================================================
#pragma once
#include <vector>
#include "WetBody.h"
#include "../render/Renderer.h"

namespace pm {

class Crowd;
class WalkNet;
class Weather;
struct Obstacle;
struct Actor;
struct HumanRig;
struct Pose;

// Points the world's questions at the street water and the weather. Call
// refresh() once a frame after both have been updated.
struct RainLinks { StreetWater* water = nullptr; Weather* weather = nullptr; };
void bindRainWorld(RainWorld& w, RainLinks& links);
void refreshRainWorld(RainWorld& w, const RainLinks& links, const Vec3& eye);

// Places on the pavement with something overhead and a wall behind. Once, when
// the scenery is known.
void findShelterSpots(const std::vector<Obstacle>& boxes, const WalkNet* walk, std::vector<ShelterSpot>& out);

class WetGear {
public:
    struct Canopy { Vec3 apex, up; float radius = 0.0f; };

    bool create(Renderer& gfx);
    void release();

    // Once a frame, on the finished poses.
    void beginFrame(const Crowd& crowd, const RainWorld& w, const Vec3& eye, float dt);
    // Drops off somebody who is soaked: the crowd's are done by beginFrame().
    void drip(const HumanRig& rig, const Pose& pose, const WetBody& wet, const Vec3& vel, float groundY, float dt);
    // The same call in every pass, next to the body it belongs to.
    void draw(Renderer& gfx, const Actor& a, bool shadowPass) const;
    void drawDrops(Renderer& gfx);
    const std::vector<Canopy>& canopies() const { return m_canopies; }

private:
    struct Drop { Vec3 pos, vel; float floor = 0.0f, size = 0.003f, rnd = 0.0f; };
    float rnd01();
    void  place(const Actor& a, Mat4& canopy, Mat4& shaft, Mat4& grip, Vec3& apex, Vec3& up, float& open) const;

    GpuMesh m_canopy, m_shaft, m_grip, m_paper;
    std::vector<Drop> m_drops;
    std::vector<ParticleVertex> m_verts;
    std::vector<Canopy> m_canopies;
    Vec3 m_wind;
    uint32_t m_rng = 0x51u;
};

} // namespace pm
